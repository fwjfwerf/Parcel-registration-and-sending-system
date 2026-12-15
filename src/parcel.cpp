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

Parcel::Parcel(int id, const std::string& sender, const std::string& recipient,
               const std::string& address)
    : id_(id),
      sender_(requiredText(sender, "Sender")),
      recipient_(requiredText(recipient, "Recipient")),
      address_(requiredText(address, "Delivery address")) {
    if (id <= 0) throw std::invalid_argument("Parcel ID must be positive.");
}
