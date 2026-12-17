#include "storage.hpp"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {
std::string parcelRecord(const Parcel& parcel) {
    std::ostringstream out;
    out << parcel.id() << ' ' << std::quoted(parcel.sender()) << ' '
        << std::quoted(parcel.recipient()) << ' ' << std::quoted(parcel.address())
        << ' ' << parcel.history().size();
    for (Stage stage : parcel.history()) {
        out << ' ' << std::quoted(stageName(stage));
        switch (stage) {
            case Stage::Assessed:
                out << ' ' << parcel.weightGrams() << ' ' << parcel.declaredValueUah();
                break;
            case Stage::Paid:
                out << ' ' << parcel.shippingFee();
                break;
            case Stage::TrackingAssigned:
                out << ' ' << std::quoted(parcel.trackingNumber());
                break;
            default: break;
        }
    }
    return out.str();
}

void replayEvent(std::istream& row, Parcel& parcel) {
    std::string event;
    row >> std::quoted(event);
    if (event == stageName(Stage::Assessed)) {
        int weight, value;
        row >> weight >> value;
        parcel.assess(weight, value);
    } else if (event == stageName(Stage::Paid)) {
        std::int64_t amount;
        row >> amount;
        parcel.pay(amount);
    } else if (event == stageName(Stage::TrackingAssigned)) {
        std::string number;
        row >> std::quoted(number);
        parcel.assignTrackingNumber();
        if (number != parcel.trackingNumber()) {
            throw std::invalid_argument("Incorrect tracking number.");
        }
    } else if (event == stageName(Stage::InTransit)) {
        parcel.handOver();
    } else if (event == stageName(Stage::OutForDelivery)) {
        parcel.sendForDelivery();
    } else if (event == stageName(Stage::Delivered)) {
        parcel.confirmDelivery();
    } else {
        throw std::invalid_argument("Unexpected entry in the status history.");
    }
}

void restoreParcel(ParcelRegistry& registry, const std::string& line) {
    std::istringstream row(line);
    row.exceptions(std::ios::badbit | std::ios::failbit);
    int id, count;
    std::string sender, recipient, address, first;
    row >> id >> std::quoted(sender) >> std::quoted(recipient) >> std::quoted(address)
        >> count >> std::quoted(first);
    auto& parcel = registry.receive(sender, recipient, address);
    if (id != parcel.id() || count < 1 || first != stageName(Stage::Received)) {
        throw std::invalid_argument("Invalid parcel ID or initial status.");
    }
    for (int i = 1; i < count; ++i) replayEvent(row, parcel);
    // Reject incomplete quoting, extra fields and data changed by normalization.
    if (parcelRecord(parcel) != line) throw std::invalid_argument("Invalid parcel data.");
}

std::string readRecord(std::istream& input) {
    std::string line;
    if (!std::getline(input, line) || input.eof()) {
        throw std::runtime_error("Incomplete parcel registry.");
    }
    if (!line.empty() && line.back() == '\r') line.pop_back();
    return line;
}
} // namespace

void saveRegistry(const ParcelRegistry& registry, const fs::path& path) {
    auto temporary = path;
    temporary += ".tmp";
    std::error_code error;
    const auto status = fs::symlink_status(temporary, error);
    if (status.type() != fs::file_type::not_found && !fs::is_regular_file(status)) {
        throw std::runtime_error("Cannot use the temporary registry file.");
    }
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    if (!out) throw std::runtime_error("Cannot open the temporary registry file.");

    out << "PARCELS 1 " << registry.parcels().size() << '\n';
    for (const auto& parcel : registry.parcels()) out << parcelRecord(parcel) << '\n';
    out.close();
    if (out) fs::rename(temporary, path, error);
    if (!out || error) {
        fs::remove(temporary, error);
        throw std::runtime_error("Cannot save the parcel registry.");
    }
}

ParcelRegistry loadRegistry(const fs::path& path) {
    ParcelRegistry registry;
    std::error_code error;
    const auto status = fs::symlink_status(path, error);
    if (status.type() == fs::file_type::not_found) return registry;
    if (error || !fs::is_regular_file(status)) {
        throw std::runtime_error("Cannot access the parcel registry.");
    }
    std::ifstream input(path, std::ios::binary);
    if (!input) throw std::runtime_error("Cannot open the parcel registry.");

    const auto header = readRecord(input);
    std::istringstream fields(header);
    std::string tag;
    int version, count;
    if (!(fields >> tag >> version >> count) || tag != "PARCELS" ||
        version != 1 || count < 0 || !fields.eof()) {
        throw std::runtime_error("Invalid parcel registry header.");
    }
    for (int i = 0; i < count; ++i) {
        try {
            restoreParcel(registry, readRecord(input));
        } catch (const std::exception&) {
            throw std::runtime_error("Invalid parcel record " + std::to_string(i + 1) + ".");
        }
    }
    if (input.peek() != std::char_traits<char>::eof() || input.bad()) {
        throw std::runtime_error("Unexpected data at the end of the registry.");
    }
    return registry;
}
