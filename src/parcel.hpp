#pragma once

#include <cstdint>
#include <string>
#include <vector>

enum class Stage {
    Received, Assessed, Paid, TrackingAssigned, InTransit, OutForDelivery, Delivered
};
const char* stageName(Stage stage);
std::int64_t parseUah(const std::string& input);
std::string formatUah(std::int64_t kopiykas);

class Parcel {
public:
    Parcel(int id, const std::string& sender, const std::string& recipient,
           const std::string& address);

    int id() const { return id_; }
    const std::string& sender() const { return sender_; }
    const std::string& recipient() const { return recipient_; }
    const std::string& address() const { return address_; }
    Stage stage() const { return history_.back(); }
    const std::vector<Stage>& history() const { return history_; }
    int weightGrams() const { return weightGrams_; }
    int declaredValueUah() const { return declaredValueUah_; }
    const std::string& trackingNumber() const { return trackingNumber_; }

    void requireStage(Stage expected) const;
    void assess(int weightGrams, int declaredValueUah);
    std::int64_t shippingFee() const;
    void pay(std::int64_t kopiykas);
    void assignTrackingNumber();
    void handOver();
    void sendForDelivery();
    void confirmDelivery();

private:
    int id_;
    std::string sender_;
    std::string recipient_;
    std::string address_;
    std::vector<Stage> history_{Stage::Received};
    int weightGrams_ = 0;
    int declaredValueUah_ = 0;
    std::string trackingNumber_;
};
