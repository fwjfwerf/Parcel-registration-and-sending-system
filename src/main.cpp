#include "registry.hpp"
#include "storage.hpp"

#include <iostream>
#include <sstream>
#include <stdexcept>
#include <utility>

namespace {
const std::filesystem::path registryFile = "parcels.txt";

std::string readLine(const char* prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw std::ios_base::failure("End of input");
    return line;
}

int readNumber(const char* prompt) {
    while (true) {
        std::istringstream input(readLine(prompt));
        int number;
        char extra;
        if (input >> number && !(input >> extra)) return number;
        std::cout << "Enter a whole number.\n";
    }
}

void showParcel(const Parcel& parcel) {
    std::cout << "\nParcel #" << parcel.id()
              << "\nStatus: " << stageName(parcel.stage())
              << "\nSender: " << parcel.sender()
              << "\nRecipient: " << parcel.recipient()
              << "\nDelivery address: " << parcel.address() << '\n';
    if (parcel.stage() != Stage::Received) {
        std::cout << "Weight: " << parcel.weightGrams() << " g\n"
                  << "Declared value: " << parcel.declaredValueUah() << " UAH\n"
                  << "Shipping fee: " << formatUah(parcel.shippingFee()) << '\n';
    }
    if (!parcel.trackingNumber().empty()) {
        std::cout << "Tracking number: " << parcel.trackingNumber() << '\n';
    }
    std::cout << "Status history:\n";
    int step = 1;
    for (Stage entry : parcel.history()) {
        std::cout << "  " << step++ << ". " << stageName(entry) << '\n';
    }
}

Parcel& selectParcel(ParcelRegistry& registry) {
    return registry.find(readNumber("Parcel ID: "));
}

void assessParcel(Parcel& parcel) {
    parcel.requireStage(Stage::Received);
    const int grams = readNumber("Weight in grams: ");
    const int value = readNumber("Declared value in whole UAH: ");
    parcel.assess(grams, value);
}

void payForShipping(Parcel& parcel) {
    parcel.requireStage(Stage::Assessed);
    std::cout << "Amount due: " << formatUah(parcel.shippingFee()) << '\n';
    parcel.pay(parseUah(readLine("Payment in UAH: ")));
}

Parcel& registerParcel(ParcelRegistry& registry) {
    const auto sender = readLine("Sender: ");
    const auto recipient = readLine("Recipient: ");
    const auto address = readLine("Delivery address: ");
    return registry.receive(sender, recipient, address);
}

void updateRegistry(ParcelRegistry& registry, int choice) {
    // Publish a change only after the new file has replaced the previous one.
    auto next = registry;
    auto& parcel = choice == 1 ? registerParcel(next) : selectParcel(next);
    switch (choice) {
        case 1: break;
        case 4: assessParcel(parcel); break;
        case 5: payForShipping(parcel); break;
        case 6: parcel.assignTrackingNumber(); break;
        case 8: parcel.handOver(); break;
        case 9: parcel.sendForDelivery(); break;
        case 10: parcel.confirmDelivery(); break;
        default: throw std::invalid_argument("Unknown menu option.");
    }
    saveRegistry(next, registryFile);
    if (choice == 1) {
        std::cout << "Parcel registered. ID: " << parcel.id() << '\n';
    } else {
        if (choice == 5) std::cout << "Payment accepted.\n";
        showParcel(parcel);
    }
    registry = std::move(next);
}

void listParcels(const ParcelRegistry& registry) {
    if (registry.parcels().empty()) std::cout << "No parcels registered.\n";
    for (const auto& parcel : registry.parcels()) {
        std::cout << '#' << parcel.id() << "  " << parcel.sender()
                  << " -> " << parcel.recipient() << "  |  " << stageName(parcel.stage()) << '\n';
    }
}

void run() {
    auto registry = loadRegistry(registryFile);
    if (!registry.parcels().empty()) {
        std::cout << "Parcels loaded: " << registry.parcels().size() << '\n';
    }
    while (true) {
        std::cout << "\nPARCEL SERVICE\n"
                     "1. Register a parcel\n"
                     "2. List parcels\n"
                     "3. Find a parcel by ID\n"
                     "4. Weigh and assess a parcel\n"
                     "5. Pay for shipping\n"
                     "6. Assign a tracking number\n"
                     "7. Track a parcel by tracking number\n"
                     "8. Hand over to the carrier\n"
                     "9. Send out for delivery\n"
                     "10. Confirm delivery to the recipient\n"
                     "0. Exit\n";
        try {
            const int choice = readNumber("Your choice: ");
            switch (choice) {
                case 0: return;
                case 2: listParcels(registry); break;
                case 3: showParcel(selectParcel(registry)); break;
                case 7: {
                    const auto number = readLine("Tracking number: ");
                    showParcel(registry.findByTrackingNumber(number));
                    break;
                }
                case 1: case 4: case 5: case 6: case 8: case 9: case 10:
                    updateRegistry(registry, choice);
                    break;
                default: std::cout << "Unknown menu option.\n";
            }
        } catch (const std::logic_error& error) {
            std::cout << error.what() << '\n';
        } catch (const std::ios_base::failure&) {
            throw;
        } catch (const std::runtime_error& error) {
            std::cout << error.what() << " Changes were not applied.\n";
        }
    }
}
} // namespace

int main() {
    try {
        run();
    } catch (const std::ios_base::failure&) {
        std::cout << "\nInput closed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << " Check parcels.txt. No changes were saved.\n";
        return 1;
    }
}
