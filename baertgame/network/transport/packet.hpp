#pragma once
#include "address.hpp"

#include <vector>

namespace baert
{
using namespace std;

/// a single packet of data send over the network, very low level
struct Packet
{
    Address from; /// who sent it
    vector<uint8_t> data; /// bytes
};

}
