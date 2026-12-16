#pragma once

#include "parcel.hpp"

#include <vector>

class ParcelRegistry {
public:
    Parcel& receive(const std::string& sender, const std::string& recipient,
                    const std::string& address);
    Parcel& find(int id);
    const Parcel& findByTrackingNumber(const std::string& number) const;
    const std::vector<Parcel>& parcels() const { return parcels_; }

private:
    std::vector<Parcel> parcels_;
};
