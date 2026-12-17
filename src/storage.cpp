#include "storage.hpp"

#include <fstream>
#include <iomanip>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {
void writeParcel(std::ostream& out, const Parcel& parcel) {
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
    out << '\n';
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
    for (const auto& parcel : registry.parcels()) writeParcel(out, parcel);
    out.close();
    if (out) fs::rename(temporary, path, error);
    if (!out || error) {
        fs::remove(temporary, error);
        throw std::runtime_error("Cannot save the parcel registry.");
    }
}
