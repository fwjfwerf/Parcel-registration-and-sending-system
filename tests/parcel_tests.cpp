#include "parcel.hpp"

#include <iostream>
#include <stdexcept>

void check(bool condition, const char* message) {
    if (!condition) throw std::runtime_error(message);
}

template<class Action>
void expectRejection(Action action) {
    try {
        action();
    } catch (const std::logic_error&) {
        return;
    }
    throw std::runtime_error("Invalid input was accepted");
}

void testIntake() {
    const Parcel box(1, "  Alex King  ", "Maya Lane", "  8 First Street\t");
    check(box.id() == 1 && box.sender() == "Alex King", "Incorrect sender or ID");
    check(box.recipient() == "Maya Lane", "Incorrect recipient");
    check(box.address() == "8 First Street", "Incorrect address");
    expectRejection([] { Parcel(0, "Alex", "Maya", "8 First Street"); });
    expectRejection([] { Parcel(1, " \t", "Maya", "8 First Street"); });
    expectRejection([] { Parcel(1, "Alex", "", "8 First Street"); });
    expectRejection([] { Parcel(1, "Alex", "Maya", ""); });
    expectRejection([] { Parcel(1, "Alex", "Maya", "First\nStreet"); });
}

int main() {
    try {
        testIntake();
        std::cout << "All parcel tests passed.\n";
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
