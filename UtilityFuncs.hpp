// Generic bit helpers, independent of PUS. Used by the layout definitions (compile-time checks),
// by the telecommand parser (reading fields) and by the telemetry serialiser (writing fields).
#pragma once

#include <cstddef>
#include <cstdint>

namespace pus {


// Converts a width in bits to a size in octets (the width must be a multiple of 8).
constexpr std::size_t octetsOf(std::size_t bits) { return bits / 8; }

// A row of `bits` ones: bitMask(3) == 0b111.
constexpr uint16_t bitMask(unsigned bits) {
    return static_cast<uint16_t>((1u << bits) - 1u);
}

// Reads the field of `bits` bits whose lowest bit is at position `shift` of `word`.
constexpr uint16_t extractField(uint16_t word, unsigned shift, unsigned bits) {
    return static_cast<uint16_t>((word >> shift) & bitMask(bits));
}

// Places `value` into a field of `bits` bits at position `shift`. A value too large for the
// field is cut to `bits` bits, so it cannot spill into the neighbouring field.
constexpr uint16_t insertField(uint16_t value, unsigned shift, unsigned bits) {
    return static_cast<uint16_t>((value & bitMask(bits)) << shift);
}

static_assert(octetsOf(16) == 2);
static_assert(bitMask(3) == 0x7 && bitMask(11) == 0x7FF && bitMask(14) == 0x3FFF);
static_assert(extractField(0x1800, 12, 1) == 1);
static_assert(extractField(0x1800, 13, 3) == 0);
static_assert(extractField(0xC001, 14, 2) == 3 && extractField(0xC001, 0, 14) == 1);
static_assert(insertField(1, 12, 1) == 0x1000);
static_assert(insertField(0x1FFF, 0, 11) == 0x07FF, "an oversized value is masked");

}  // namespace pus