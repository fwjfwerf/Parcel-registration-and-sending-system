#include "parcel.hpp"

#include <iostream>
#include <stdexcept>

namespace {
std::string readLine(const char* prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw std::ios_base::failure("End of input");
    return line;
}

void showParcel(const Parcel& parcel) {
    std::cout << "\nParcel #" << parcel.id()
              << "\nSender: " << parcel.sender()
              << "\nRecipient: " << parcel.recipient()
              << "\nDelivery address: " << parcel.address() << '\n';
}

void run() {
    std::cout << "PARCEL SERVICE\n";
    while (true) {
        try {
            const auto sender = readLine("Sender: ");
            const auto recipient = readLine("Recipient: ");
            const auto address = readLine("Delivery address: ");
            Parcel parcel(1, sender, recipient, address);
            showParcel(parcel);
            return;
        } catch (const std::invalid_argument& error) {
            std::cout << error.what() << '\n';
        }
    }
}
} // namespace

int main() {
    try {
        run();
    } catch (const std::ios_base::failure&) {
        std::cout << "\nInput closed.\n";
    }
}
