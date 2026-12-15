#pragma once

#include <string>

class Parcel {
public:
    Parcel(int id, const std::string& sender, const std::string& recipient,
           const std::string& address);

    int id() const { return id_; }
    const std::string& sender() const { return sender_; }
    const std::string& recipient() const { return recipient_; }
    const std::string& address() const { return address_; }

private:
    int id_;
    std::string sender_;
    std::string recipient_;
    std::string address_;
};
