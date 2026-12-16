#include "parcel.hpp"

#include <charconv>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace {
std::string requiredText(const std::string& text, const std::string& field) {
    const auto first = text.find_first_not_of(" \t");
    if (first == std::string::npos || text.find_first_of("\r\n") != std::string::npos) {
        throw std::invalid_argument(field + " must contain text on one line.");
    }
    const auto last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}
} // namespace

const char* stageName(Stage stage) {
    switch (stage) {
        case Stage::Received: return "Received";
        case Stage::Assessed: return "Assessed";
        case Stage::Paid: return "Paid";
        case Stage::TrackingAssigned: return "Tracking assigned";
        case Stage::InTransit: return "In transit";
        case Stage::OutForDelivery: return "Out for delivery";
        case Stage::Delivered: return "Delivered";
    }
    throw std::invalid_argument("Unknown parcel stage.");
}

Parcel::Parcel(int id, const std::string& sender, const std::string& recipient,
               const std::string& address)
    : id_(id),
      sender_(requiredText(sender, "Sender")),
      recipient_(requiredText(recipient, "Recipient")),
      address_(requiredText(address, "Delivery address")) {
    if (id <= 0) throw std::invalid_argument("Parcel ID must be positive.");
}

void Parcel::requireStage(Stage expected) const {
    if (stage() != expected) {
        throw std::logic_error(std::string("Action unavailable. Current status: ") +
                               stageName(stage()) + ". Expected: " + stageName(expected) + ".");
    }
}

void Parcel::assess(int weightGrams, int declaredValueUah) {
    requireStage(Stage::Received);
    if (weightGrams <= 0) throw std::invalid_argument("Weight must be positive.");
    if (declaredValueUah <= 0) throw std::invalid_argument("Declared value must be positive.");

    history_.push_back(Stage::Assessed);
    weightGrams_ = weightGrams;
    declaredValueUah_ = declaredValueUah;
}

std::int64_t Parcel::shippingFee() const {
    if (stage() == Stage::Received) {
        throw std::logic_error("Weigh the parcel and enter its declared value first.");
    }
    // Sample tariff in kopiykas: 50 UAH plus 12 UAH per started kg and 1% of value.
    constexpr std::int64_t baseFee = 5000;
    constexpr std::int64_t perKg = 1200;
    const auto kilograms = (weightGrams_ + 999LL) / 1000;
    const auto valueFee = declaredValueUah_; // One kopiyka per declared hryvnia.
    return baseFee + perKg * kilograms + valueFee;
}

void Parcel::pay(std::int64_t kopiykas) {
    requireStage(Stage::Assessed);
    if (kopiykas != shippingFee()) {
        throw std::invalid_argument("Payment must equal the shipping fee.");
    }
    history_.push_back(Stage::Paid);
}

void Parcel::assignTrackingNumber() {
    requireStage(Stage::Paid);
    // Registry IDs are unique. Padding never truncates a longer ID.
    std::ostringstream number;
    number << "PKG-" << std::setfill('0') << std::setw(6) << id_;
    auto tracking = number.str();
    history_.push_back(Stage::TrackingAssigned);
    trackingNumber_.swap(tracking);
}

void Parcel::handOver() {
    requireStage(Stage::TrackingAssigned);
    history_.push_back(Stage::InTransit);
}

void Parcel::sendForDelivery() {
    requireStage(Stage::InTransit);
    history_.push_back(Stage::OutForDelivery);
}

void Parcel::confirmDelivery() {
    requireStage(Stage::OutForDelivery);
    history_.push_back(Stage::Delivered);
}

std::int64_t parseUah(const std::string& input) {
    std::string digits = requiredText(input, "Amount");
    const auto point = digits.find('.');
    if (point == std::string::npos) {
        digits += "00";
    } else {
        const auto decimals = digits.size() - point - 1;
        if (point == 0 || decimals == 0 || decimals > 2) {
            throw std::invalid_argument("Enter a UAH amount such as 83.05.");
        }
        digits.erase(point, 1);
        if (decimals == 1) digits += '0';
    }
    std::int64_t amount = 0;
    const char* end = digits.data() + digits.size();
    const auto result = std::from_chars(digits.data(), end, amount);
    if (digits.front() == '-' || result.ec != std::errc{} || result.ptr != end) {
        throw std::invalid_argument("Invalid UAH amount.");
    }
    return amount;
}

std::string formatUah(std::int64_t kopiykas) {
    if (kopiykas < 0) throw std::invalid_argument("Amount cannot be negative.");
    std::ostringstream text;
    text << kopiykas / 100 << '.' << std::setfill('0') << std::setw(2)
         << kopiykas % 100 << " UAH";
    return text.str();
}
