#include "parcel.hpp"
#include "registry.hpp"

#include <iostream>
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

int main() {
    try {
        testIntake();
        testRegistry();
        testAssessment();
        std::cout << "All parcel tests passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
