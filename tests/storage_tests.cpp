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
} // namespace

int main() {
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = fs::temp_directory_path() / ("parcel-test-" + std::to_string(stamp));
    if (!fs::create_directory(dir)) return 1;
    try {
        testSave(dir / "parcels.txt");
        std::cout << "All storage tests passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        fs::remove_all(dir);
        return 1;
    }
    fs::remove_all(dir);
}
