#include "fake_transport.hpp"

namespace baert
{
FakeTransport::FakeTransport(FakeNetwork network, Address self, size_t max_payload)
    : network(network), self(self), max_payload(max_payload)
{
}

void FakeTransport::Send(Address to, span<const uint8_t> data)
{
    if (data.size() > MaxPayload())
        return;

    // fake packet loss, for example with loss 0.1 this is true 10% of the time
    if (bernoulli_distribution(network.loss)(network.rng))
        return;

    // fake jitter (packet send time irregularity), pick a random extra delay from 0 to network.jiter
    auto extra = uniform_int_distribution<chrono::steady_clock::rep>(0, network.jitter.count());

    // arrival time of the packet = current fake time + latency + jitter
    auto at = network.now + network.latency + chrono::steady_clock::duration(extra(network.rng));

    // add the packets to packets that should arrive at the arrival time
    network.queue.insert({at, {self, to, {data.begin(), data.end()}}});
}

bool FakeTransport::Receive(Packet &out)
{
    // walks through packets that have arrived by now
    for (auto it = network.queue.begin(); // start at the beginning of the queue
        it != network.queue.end() && it->first <= network.now; // iterator didnt reach the end and packet arrives at a moment inferior to the current fake time
        ++it) // move it to next element of queue
    {
        // if its not for us
        if (it->second.to != self)
            continue;

        out.from = it->second.from;
        out.data = std::move(it->second.data);
        network.queue.erase(it); // we handled the packet, now remove it

        return true;
    }
    return false;
}

size_t FakeTransport::MaxPayload() const
{
    return max_payload;
}
} // baert