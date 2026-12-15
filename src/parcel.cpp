#include "parcel.hpp"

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
    if (stage_ != expected) {
        throw std::logic_error(std::string("Action unavailable. Current status: ") +
                               stageName(stage_) + ". Expected: " + stageName(expected) + ".");
    }
}

void Parcel::assess(int weightGrams, int declaredValueUah) {
    requireStage(Stage::Received);
    if (weightGrams <= 0) throw std::invalid_argument("Weight must be positive.");
    if (declaredValueUah <= 0) throw std::invalid_argument("Declared value must be positive.");

    weightGrams_ = weightGrams;
    declaredValueUah_ = declaredValueUah;
    stage_ = Stage::Assessed;
}
