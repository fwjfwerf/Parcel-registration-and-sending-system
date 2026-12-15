#pragma once

#include <cstdint>
#include <string>

enum class Stage { Received, Assessed };
const char* stageName(Stage stage);
std::string formatUah(std::int64_t kopiykas);

class Parcel {
public:
    Parcel(int id, const std::string& sender, const std::string& recipient,
           const std::string& address);

    int id() const { return id_; }
    const std::string& sender() const { return sender_; }
    const std::string& recipient() const { return recipient_; }
    const std::string& address() const { return address_; }
    Stage stage() const { return stage_; }
    int weightGrams() const { return weightGrams_; }
    int declaredValueUah() const { return declaredValueUah_; }

    void requireStage(Stage expected) const;
    void assess(int weightGrams, int declaredValueUah);
    std::int64_t shippingFee() const;

private:
    int id_;
    std::string sender_;
    std::string recipient_;
    std::string address_;
    Stage stage_ = Stage::Received;
    int weightGrams_ = 0;
    int declaredValueUah_ = 0;
};
