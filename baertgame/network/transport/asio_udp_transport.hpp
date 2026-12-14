#pragma once
#include "i_transport.hpp"

#include <map>
#include <boost/asio.hpp>
#include <boost/unordered/unordered_flat_map.hpp>

namespace baert
{
using boost::asio::ip::udp;

class AsioUdpTransport : public ITransport
{
    udp::socket socket;
public:
    AsioUdpTransport(boost::asio::io_context& io, uint16_t port = 0);

    size_t MaxPayload() const override;
    void Send(Address to, span<const uint8_t> data) override;
    bool Receive(Packet &out) override;
};
} // namespace baert
