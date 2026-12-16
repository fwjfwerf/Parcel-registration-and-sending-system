#include "parcel.hpp"
#include "registry.hpp"

#include <iostream>
#include <limits>
#include <stdexcept>

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template<class Action>
void expectRejection(Action action) {
    try {
        action();
    } catch (const std::logic_error&) {
        return;
    }
    throw std::runtime_error("Invalid input was accepted");
}

void testIntake() {
    const Parcel box(1, "  Alex King  ", "Maya Lane", "  8 First Street\t");
    check(box.id() == 1 && box.sender() == "Alex King", "Incorrect sender or ID");
    check(box.recipient() == "Maya Lane", "Incorrect recipient");
    check(box.address() == "8 First Street", "Incorrect address");
    expectRejection([] { Parcel(0, "Alex", "Maya", "8 First Street"); });
    expectRejection([] { Parcel(1, " \t", "Maya", "8 First Street"); });
    expectRejection([] { Parcel(1, "Alex", "", "8 First Street"); });
    expectRejection([] { Parcel(1, "Alex", "Maya", ""); });
    expectRejection([] { Parcel(1, "Alex", "Maya", "First\nStreet"); });
}

void testRegistry() {
    ParcelRegistry registry;
    check(registry.parcels().empty(), "Registry should start empty");
    expectRejection([&] { registry.find(1); });
    const int id = registry.receive("Alex", "Maya", "8 First Street").id();
    expectRejection([&] { registry.receive("John", "", "25 Green Road"); });
    const int second = registry.receive("Alex", "Maya", "25 Green Road").id();
    check(id == 1 && second == 2, "Failed registration consumed an ID");
    check(registry.find(1).address() == "8 First Street", "First address changed");
    check(registry.find(2).address() == "25 Green Road", "Wrong parcel selected");
    expectRejection([&] { registry.find(-1); });
    expectRejection([&] { registry.find(3); });
}

void testAssessment() {
    Parcel box(1, "Alex", "Maya", "8 First Street");
    check(box.stage() == Stage::Received, "Incorrect initial stage");
    for (int invalid : {0, -1}) {
        expectRejection([&] { box.assess(invalid, 900); });
        expectRejection([&] { box.assess(1250, invalid); });
    }
    check(box.stage() == Stage::Received && box.weightGrams() == 0 &&
          box.declaredValueUah() == 0, "An invalid assessment changed the parcel");
    box.assess(1250, 900);
    check(box.stage() == Stage::Assessed, "Assessment was not recorded");
    expectRejection([&] { box.assess(100, 10); });
    check(box.weightGrams() == 1250 && box.declaredValueUah() == 900,
          "The original assessment was overwritten");
}

void testShippingFee() {
    const auto quote = [](int grams, int value) {
        Parcel box(1, "Alex", "Maya", "8 First Street");
        box.assess(grams, value);
        return box.shippingFee();
    };
    Parcel pending(1, "Alex", "Maya", "8 First Street");
    expectRejection([&] { pending.shippingFee(); });
    check(quote(1, 1) == 6201, "Incorrect fee for a small parcel");
    check(quote(1000, 500) == 6700, "A full kilogram was rounded up twice");
    check(quote(1001, 500) == 7900, "A partial kilogram was not charged");
    check(formatUah(quote(1250, 900)) == "83.00 UAH", "Incorrect example quote");
    check(formatUah(quote(1250, 905)) == "83.05 UAH", "Incorrect fractional amount");
    check(formatUah(0) == "0.00 UAH", "Incorrect zero amount");
    expectRejection([] { formatUah(-1); });
    const int maxInt = std::numeric_limits<int>::max();
    check(quote(maxInt, maxInt) > maxInt, "Fee arithmetic overflowed");
}

void testPayment() {
    check(parseUah("83") == 8300 && parseUah("83.5") == 8350, "Incorrect scale");
    check(parseUah(" 83.05 ") == 8305, "Lost a leading fractional zero");
    check(parseUah("92233720368547758.07") == std::numeric_limits<std::int64_t>::max(),
          "Maximum amount was not parsed correctly");
    for (const auto* input : {"", "-1", "-0", ".05", "83.", "83.005", "8.3.",
                              "83,05", "1e2", "83 UAH", "92233720368547758.08"}) {
        expectRejection([&] { parseUah(input); });
    }
    Parcel box(1, "Alex", "Maya", "8 First Street");
    expectRejection([&] { box.pay(8305); });
    box.assess(1250, 905);
    for (int amount : {-1, 0, 8304, 8306}) {
        expectRejection([&] { box.pay(amount); });
        check(box.stage() == Stage::Assessed, "Incorrect payment changed the status");
    }
    box.pay(parseUah("83.05"));
    check(box.stage() == Stage::Paid, "Correct payment was not recorded");
    expectRejection([&] { box.pay(8305); });
    expectRejection([&] { box.assess(1, 1); });
}

void testTrackingNumbers() {
    ParcelRegistry registry;
    registry.receive("Alex", "Maya", "8 First Street");
    registry.receive("Alex", "Maya", "8 First Street");
    for (int id : {2, 1}) {
        auto& box = registry.find(id);
        expectRejection([&] { box.assignTrackingNumber(); });
        box.assess(1000, 500);
        expectRejection([&] { box.assignTrackingNumber(); });
        check(box.trackingNumber().empty(), "An unpaid parcel has a tracking number");
        box.pay(box.shippingFee());
        box.assignTrackingNumber();
        check(box.stage() == Stage::TrackingAssigned, "Tracking was not recorded");
        expectRejection([&] { box.assignTrackingNumber(); });
    }
    check(registry.find(1).trackingNumber() == "PKG-000001", "Wrong first number");
    check(registry.find(2).trackingNumber() == "PKG-000002", "Wrong second number");
    Parcel large(1000001, "Alex", "Maya", "8 First Street");
    large.assess(1, 1);
    large.pay(large.shippingFee());
    large.assignTrackingNumber();
    check(large.trackingNumber() == "PKG-1000001", "A large ID was truncated");
}

void testTrackingLookup() {
    ParcelRegistry registry;
    registry.receive("Alex", "Maya", "8 First Street");
    auto& second = registry.receive("Alex", "Maya", "90 Green Road");
    expectRejection([&] { registry.findByTrackingNumber(""); });
    expectRejection([&] { registry.findByTrackingNumber("PKG-000002"); });
    second.assess(1250, 905);
    second.pay(8305);
    second.assignTrackingNumber();
    for (const auto* wrong : {"", "2", "PKG-000001", "PKG-000002X", "PKG-00000"}) {
        expectRejection([&] { registry.findByTrackingNumber(wrong); });
    }
    const auto& result = registry.findByTrackingNumber("PKG-000002");
    check(result.id() == 2 && result.address() == "90 Green Road", "Wrong tracking match");
    check(registry.find(1).stage() == Stage::Received, "Lookup changed another parcel");
}

void testHandover() {
    Parcel box(1, "Alex", "Maya", "8 First Street");
    expectRejection([&] { box.handOver(); });
    box.assess(1250, 905);
    expectRejection([&] { box.handOver(); });
    box.pay(8305);
    expectRejection([&] { box.handOver(); });
    box.assignTrackingNumber();
    box.handOver();
    expectRejection([&] { box.handOver(); });
    expectRejection([&] { box.assignTrackingNumber(); });
    check(box.stage() == Stage::InTransit, "Handover failed");
    check(box.trackingNumber() == "PKG-000001", "Handover changed the tracking number");
}

void testDelivery() {
    ParcelRegistry registry;
    auto& box = registry.receive("Alex", "Maya", "8 First Street");
    box.assess(1250, 905);
    box.pay(8305);
    box.assignTrackingNumber();
    expectRejection([&] { box.sendForDelivery(); });
    box.handOver();
    expectRejection([&] { box.confirmDelivery(); });
    check(box.stage() == Stage::InTransit, "Skipped the courier");
    box.sendForDelivery();
    check(box.stage() == Stage::OutForDelivery, "Courier handoff failed");
    expectRejection([&] { box.sendForDelivery(); });
    box.confirmDelivery();
    expectRejection([&] { box.assess(1, 1); });
    expectRejection([&] { box.pay(8305); });
    expectRejection([&] { box.assignTrackingNumber(); });
    expectRejection([&] { box.handOver(); });
    expectRejection([&] { box.sendForDelivery(); });
    expectRejection([&] { box.confirmDelivery(); });
    const auto& delivered = registry.findByTrackingNumber("PKG-000001");
    check(delivered.stage() == Stage::Delivered, "Delivery status changed");
    check(delivered.shippingFee() == 8305, "Delivery changed the original fee");
}

void testStatusHistory() {
    ParcelRegistry registry;
    registry.receive("Nora", "Maya", "90 Green Road");
    auto& box = registry.receive("Alex", "Maya", "8 First Street");
    const std::vector<Stage> received{Stage::Received};
    expectRejection([&] { box.assess(0, 905); });
    check(box.history() == received, "Invalid assessment created an event");
    box.assess(1250, 905);
    expectRejection([&] { box.pay(8304); });
    box.pay(8305);
    expectRejection([&] { box.handOver(); });
    box.assignTrackingNumber();
    box.handOver();
    expectRejection([&] { box.confirmDelivery(); });
    box.sendForDelivery();
    box.confirmDelivery();
    expectRejection([&] { box.confirmDelivery(); });
    const std::vector<Stage> expected{
        Stage::Received, Stage::Assessed, Stage::Paid, Stage::TrackingAssigned,
        Stage::InTransit, Stage::OutForDelivery, Stage::Delivered
    };
    const auto& tracked = registry.findByTrackingNumber("PKG-000002");
    check(tracked.history() == expected, "Missing, duplicate or out-of-order event");
    check(registry.find(2).history() == expected, "History differs by lookup method");
    check(registry.find(1).history() == received, "Histories were mixed");
}

int main() {
    try {
        testIntake();
        testRegistry();
        testAssessment();
        testShippingFee();
        testPayment();
        testTrackingNumbers();
        testTrackingLookup();
        testHandover();
        testDelivery();
        testStatusHistory();
        std::cout << "All parcel tests passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
