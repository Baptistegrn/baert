#pragma once
#include "i_transport.hpp"

#include <chrono>
#include <map>
#include <random>

namespace baert
{
struct FakeNetwork
{
    struct InFlight
    {
        Address from;
        Address to;
        vector<uint8_t> data;
    };

    chrono::steady_clock::time_point now;
    chrono::steady_clock::duration latency;
    chrono::steady_clock::duration jitter;
    double loss; // 0.0 to 1.0
    mt19937 rng;
    multimap<chrono::steady_clock::time_point, InFlight> queue; // which packets arrive when
};

class FakeTransport : public ITransport
{
    size_t max_payload;
    FakeNetwork network;
    Address self;
public:
    FakeTransport(FakeNetwork network, Address self, size_t max_payload = 1200);

    void Send(Address to, span<const uint8_t> data) override;
    bool Receive(Packet &out) override;
    size_t MaxPayload() const override;
};
} // namespace baert
