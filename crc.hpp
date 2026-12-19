//Packet Error Control
//Stubbed as allowed by the exercise: the "calculated" value is always the same constant.
//To use a real CRC-16-CCITT, only the body of computePacketErrorControl() has to change.

#pragma once

#include <cstddef>
#include <cstdint>

namespace pus {

constexpr uint16_t StubPacketErrorControl = 0xDEAD;

uint16_t computePacketErrorControl(const uint8_t* data, std::size_t size);

}  // namespace pus