//PUS (ECSS-E-70-41A) mission constants, services, failure codes and packet structures
//The wire format (widths, shifts, sizes, field values) is in pus_layout.hpp

#pragma once

#include <cstddef>
#include <cstdint>

#include "PUS_layout.hpp"   // also provides Bytes

namespace pus {

//Mission constants
//APID used by this application process for the telemetry it sends.
//NOTE: the standard reserves APID 0 for the time packet; 0 is used because the exercise's example does.
constexpr uint16_t MissionApplicationProcessId = 0;


//Telecommand verification service (Service Type 1)
constexpr uint8_t TelecommandVerificationServiceType         = 1;
constexpr uint8_t TelecommandAcceptanceReportSuccess         = 1;   // (1,1)
constexpr uint8_t TelecommandAcceptanceReportFailure         = 2;   // (1,2)
constexpr uint8_t TelecommandExecutionReportSuccess          = 7;   // (1,7)

//Source data of (1,1) and (1,7): Telecommand Packet ID (2 bytes) + Packet Sequence Control (2 bytes),
//copied from the header of the telecommand the report refers to.
constexpr std::size_t TelecommandPacketIdSize = PacketIdSize;

//Code of the Telecommand Acceptance Report - Failure (1,2)
//0..5 are the standard values for the acceptance stage (ECSS-E-70-41A 6.3.2);
//6 and above are application process specific.
enum class TelecommandAcceptanceFailureCode : uint8_t {
    IllegalApid                          = 0,   // illegal APID (PAC error)
    IncompleteOrInvalidLengthPacket      = 1,
    IncorrectChecksum                    = 2,
    IllegalPacketType                    = 3,   // unknown Service Type
    IllegalPacketSubtype                 = 4,   // unknown Service Subtype
    IllegalOrInconsistentApplicationData = 5,

    IllegalVersionNumber                 = 6,
    NotATelecommandPacket                = 7,
    MissingDataFieldHeader               = 8,
    IllegalTcPacketPusVersionNumber      = 9,
    IllegalCcsdsSecondaryHeaderFlag      = 10,
    UndecodableInput                     = 11,  // the input line is not valid hexadecimal
};


//Test service (Service Type 17)
constexpr uint8_t TestServiceType       = 17;
constexpr uint8_t PerformConnectionTest = 1;   // (17,1) telecommand, application data: none
constexpr uint8_t LinkConnectionReport  = 2;   // (17,2) telemetry,   source data: none


//Decoded telecommand packet
struct TelecommandPacket {
    //Packet Header
    uint8_t       versionNumber = 0;
    PacketType    type = PacketType::TelemetrySourcePacket;
    bool          dataFieldHeaderFlag = false;
    uint16_t      applicationProcessId = 0;
    SequenceFlags sequenceFlags = SequenceFlags::ContinuationPacket;
    uint16_t      sequenceCount = 0;
    uint16_t      packetLength = 0;           // as transmitted: bytes in the Packet Data Field - 1
    uint16_t      packetId = 0;               // the Packet ID word as received
    uint16_t      packetSequenceControl = 0;  // the Packet Sequence Control word as received

    //Data Field Header
    bool    ccsdsSecondaryHeaderFlag = false;
    uint8_t tcPacketPusVersionNumber = 0;
    uint8_t ack = 0;
    uint8_t serviceType = 0;
    uint8_t serviceSubtype = 0;
    uint8_t sourceId = 0;

    Bytes    applicationData;
    uint16_t packetErrorControl = 0;
};

//Telemetry source packet to be sent
struct TelemetrySourcePacket {
    uint16_t      applicationProcessId = MissionApplicationProcessId;
    GroupingFlags groupingFlags = GroupingFlags::StandAlonePacket;
    uint16_t      sourceSequenceCount = 0;   // assigned when the packet is released
    uint8_t       serviceType = 0;
    uint8_t       serviceSubtype = 0;
    uint8_t       packetSubcounter = 0;
    Bytes         sourceData;
};

}  // namespace pus