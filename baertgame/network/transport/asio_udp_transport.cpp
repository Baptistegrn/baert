#include "asio_udp_transport.hpp"

namespace baert
{
AsioUdpTransport::AsioUdpTransport(boost::asio::io_context &io, uint16_t port)
    : socket(io, udp::endpoint(udp::v4(), port))
{
    socket.non_blocking(true);
}

size_t AsioUdpTransport::MaxPayload() const
{
    return 1400; // a bit below ethernet MTU
}

void AsioUdpTransport::Send(Address to, span<const uint8_t> data)
{
    if (data.size() > MaxPayload())
        return; // todo log

    auto endpoint = udp::endpoint(boost::asio::ip::address_v4(to.ip), to.port);
    auto ec = boost::system::error_code();
    socket.send_to(boost::asio::buffer(data.data(), data.size()), endpoint, 0, ec);
}

bool AsioUdpTransport::Receive(Packet &out)
{
    auto from = udp::endpoint();
    auto ec = boost::system::error_code();
    out.data.resize(MaxPayload());

    auto n = socket.receive_from(boost::asio::buffer(out.data), from, 0, ec);
    if (ec)
        return false; // todo better handling
    if (n > MaxPayload())
        return false; // todo better handling

    out.data.resize(n);
    out.from = {.ip = from.address().to_v4().to_uint(), .port = from.port()};

    return true;
}
} // namespace baert