//The application process: decides which telemetry answers an incoming telecommand

#pragma once

#include <vector>

#include "PUS_types.hpp"

namespace pus {

class Engine {
public:
    //A telecommand as received (bytes) -> the telemetry packets to send, in the order to send them.
    //  accepted:  TM(1,1) if the Ack field asks for it, the service's own report (TM(17,2)),
    //             TM(1,7) if the Ack field asks for it
    //  rejected:  one TM(1,2) with the failure Code
    std::vector<Bytes> handleTelecommand(const Bytes& raw);

    //An input line that is not valid hexadecimal: one TM(1,2), Code UndecodableInput.
    //Nothing of the telecommand is known, so its Packet ID and Packet Sequence Control are sent as 0.
    std::vector<Bytes> handleUndecodableInput();

private:
    //Gives the packet its Source Sequence Count and turns it into bytes
    Bytes release(TelemetrySourcePacket tm);

    std::vector<Bytes> reject(uint16_t telecommandPacketId, uint16_t packetSequenceControl,
                              TelecommandAcceptanceFailureCode code);

    uint16_t nextSourceSequenceCount_ = 1;
};

}  // namespace pus