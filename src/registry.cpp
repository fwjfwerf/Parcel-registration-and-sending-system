#include "registry.hpp"

#include <algorithm>
#include <stdexcept>

Parcel& ParcelRegistry::receive(const std::string& sender, const std::string& recipient,
                                const std::string& address) {
    const int id = static_cast<int>(parcels_.size()) + 1;
    return parcels_.emplace_back(id, sender, recipient, address);
}

Parcel& ParcelRegistry::find(int id) {
    const auto match = std::find_if(parcels_.begin(), parcels_.end(),
                                    [id](const Parcel& parcel) { return parcel.id() == id; });
    if (match == parcels_.end()) throw std::invalid_argument("Parcel ID not found.");
    return *match;
}

const Parcel& ParcelRegistry::findByTrackingNumber(const std::string& number) const {
    if (number.empty()) throw std::invalid_argument("Enter a tracking number.");
    const auto match = std::find_if(parcels_.begin(), parcels_.end(),
        [&number](const Parcel& parcel) { return parcel.trackingNumber() == number; });
    if (match == parcels_.end()) throw std::invalid_argument("Tracking number not found.");
    return *match;
}
