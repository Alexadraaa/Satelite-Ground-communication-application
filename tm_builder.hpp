//Building of outgoing telemetry: report packets and their serialisation to bytes

#pragma once

#include "PUS_types.hpp"

namespace pus {

//Telemetry source packet -> bytes: Packet Header, Data Field Header, Source Data, Packet Error Control.
//Returns an empty Bytes if the Source Data is too large for the 16-bit Packet Length.
Bytes serialiseTm(const TelemetrySourcePacket& tm);

//Telecommand verification reports. The two words come from the telecommand the report refers to.
//The Source Sequence Count is not set here: it is assigned when the packet is released.
TelemetrySourcePacket makeAcceptanceSuccessReport(uint16_t telecommandPacketId,
                                                  uint16_t packetSequenceControl);        // (1,1)
TelemetrySourcePacket makeAcceptanceFailureReport(uint16_t telecommandPacketId,
                                                  uint16_t packetSequenceControl,
                                                  TelecommandAcceptanceFailureCode code); // (1,2)
TelemetrySourcePacket makeExecutionSuccessReport(uint16_t telecommandPacketId,
                                                   uint16_t packetSequenceControl);       // (1,7)

//Link Connection Report (17,2): no source data
TelemetrySourcePacket makeLinkConnectionReport();

}  // namespace pus