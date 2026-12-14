#pragma once
#include "address.hpp"
#include "packet.hpp"

#include <cstdint>
#include <span>
namespace baert
{

/// interface to represent network transport layer, such as UDP or TCP
struct ITransport
{
    virtual ~ITransport() = default;

    /// max size a single packet can be, above that, we have to split it (from a layer above transport)
    virtual size_t MaxPayload() const = 0;

    /// send a packet to a peer `to` with the given data
    virtual void Send(Address to, span<const uint8_t> data) = 0;

    /// receives a packet from any peer, returns true if a packet was received, false otherwise
    virtual bool Receive(Packet& out) = 0;
};

} // namespace baert
