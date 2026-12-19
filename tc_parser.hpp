//Decoding and validation of an incoming telecommand

#pragma once

#include "PUS_types.hpp"

namespace pus {

struct ParseResult {
    bool ok = false;
    TelecommandPacket tc;                                   // valid only if ok
    TelecommandAcceptanceFailureCode failure =
        TelecommandAcceptanceFailureCode::IncompleteOrInvalidLengthPacket;   // valid only if !ok
    uint16_t telecommandPacketId = 0;     // best effort, filled even when the packet is invalid
    uint16_t packetSequenceControl = 0;   // (used as the source data of the failure report)
};

ParseResult parseTc(const Bytes& raw);

}  // namespace pus