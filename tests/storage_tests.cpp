#include "storage.hpp"

#include <chrono>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

namespace {
void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

std::string readFile(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    check(in.is_open(), "Missing registry file");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void testSave(const fs::path& file) {
    ParcelRegistry registry;
    auto& parcel = registry.receive("Alex \"AJ\" King", "Maya Lane", "8 First\\West");
    saveRegistry(registry, file);
    check(readFile(file) ==
          "PARCELS 1 1\n"
          "1 \"Alex \\\"AJ\\\" King\" \"Maya Lane\" \"8 First\\\\West\" 1 \"Received\"\n",
          "Incorrect quoting or initial status");

    parcel.assess(1250, 905);
    parcel.pay(8305);
    parcel.assignTrackingNumber();
    parcel.handOver();
    registry.receive("Nora", "Maya", "90 Green Road");
    saveRegistry(registry, file);
    const auto saved = readFile(file);
    check(saved.find("PARCELS 1 2\n") == 0, "Wrong record count");
    check(saved.find("5 \"Received\" \"Assessed\" 1250 905 \"Paid\" 8305 "
                     "\"Tracking assigned\" \"PKG-000001\" \"In transit\"\n") !=
          std::string::npos, "Lost parcel events");
    auto temporary = file;
    temporary += ".tmp";
    check(!fs::exists(temporary), "Left a temporary file after saving");

    fs::create_directory(temporary);
    bool rejected = false;
    try {
        saveRegistry(ParcelRegistry{}, file);
    } catch (const std::runtime_error&) {
        rejected = true;
    }
    check(rejected && readFile(file) == saved, "Failed save damaged the registry");
    fs::remove(temporary);
}

void testRestore(const fs::path& file) {
    auto registry = loadRegistry(file);
    check(registry.parcels().empty() && !fs::exists(file), "Missing file handling failed");
    saveRegistry(registry, file);
    check(loadRegistry(file).parcels().empty(), "Empty registry failed to load");

    for (int step = 1; step <= 7; ++step) {
        auto& box = registry.receive("Alex \"AJ\" King", "Maya Lane", "8 First\\West");
        if (step >= 2) box.assess(1250, 905);
        if (step >= 3) box.pay(8305);
        if (step >= 4) box.assignTrackingNumber();
        if (step >= 5) box.handOver();
        if (step >= 6) box.sendForDelivery();
        if (step == 7) box.confirmDelivery();
    }
    saveRegistry(registry, file);
    const auto original = readFile(file);
    auto restored = loadRegistry(file);
    for (const auto& box : registry.parcels()) {
        const auto& copy = restored.find(box.id());
        check(copy.history() == box.history(), "Restored history differs");
        check(copy.sender() == box.sender() && copy.address() == box.address(),
              "Quoted text did not survive a restart");
    }
    saveRegistry(restored, file);
    check(readFile(file) == original, "Round trip changed the saved records");
    check(restored.findByTrackingNumber("PKG-000007").stage() == Stage::Delivered,
          "Delivered parcel lost its tracking number");
    restored.find(5).sendForDelivery();
    restored.find(5).confirmDelivery();
    auto& next = restored.receive("Nora", "Maya", "90 Green Road");
    next.assess(1000, 500);
    next.pay(6700);
    next.assignTrackingNumber();
    check(next.id() == 8 && next.trackingNumber() == "PKG-000008", "Reused a number");
}

void expectInvalid(const fs::path& file, const std::string& data) {
    std::ofstream(file, std::ios::binary) << data;
    try {
        loadRegistry(file);
    } catch (const std::runtime_error&) {
        check(readFile(file) == data, "Loading a damaged file modified it");
        return;
    }
    throw std::runtime_error("Accepted a damaged registry");
}

void testInvalidRecords(const fs::path& file) {
    const std::string header = "PARCELS 1 1\n";
    const std::string box = "1 \"Alex\" \"Maya\" \"8 First Street\" ";
    const std::string first = box + "1 \"Received\"\n";
    const std::string assessed = "\"Received\" \"Assessed\" 1250 905 ";
    expectInvalid(file, "");
    expectInvalid(file, "PARCELS 2 0\n");
    expectInvalid(file, header);
    expectInvalid(file, header + first.substr(0, first.size() - 1));
    expectInvalid(file, header + first + first);
    expectInvalid(file, "PARCELS 1 2\n" + first + first);
    expectInvalid(file, header + box + "1 \"Delivered\"\n");
    expectInvalid(file, header + box + "2 \"Received\" \"Delivered\"\n");
    expectInvalid(file, header + box + "2 \"Received\" \"Assessed\" 0 905\n");
    expectInvalid(file, header + box + "3 " + assessed + "\"Paid\" 8304\n");
    expectInvalid(file, header + box + "4 " + assessed +
                  "\"Paid\" 8305 \"Tracking assigned\" \"PKG-000002\"\n");
    expectInvalid(file, header + box + "2 \"Received\"\n");
    expectInvalid(file, header + box + "1 \"Received\" extra\n");
}
} // namespace

int main() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("parcel-test-" + std::to_string(stamp));
    if (!fs::create_directory(dir)) return 1;
    try {
        testSave(dir / "parcels.txt");
        testRestore(dir / "restored.txt");
        testInvalidRecords(dir / "invalid.txt");
        std::cout << "All storage tests passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        fs::remove_all(dir);
        return 1;
    }
    fs::remove_all(dir);
}
