//PUS (ECSS-E-70-41A) types and constants

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

#include "UtilityFuncs.hpp"

namespace pus{

    using Bytes = std::vector<uint8_t>;

//Packet ID (16 bits): | Version Number | Type | Data Field Header Flag | Application Process ID |
constexpr unsigned VersionNumberBits        = 3;
constexpr unsigned TypeBits                 = 1;
constexpr unsigned DataFieldHeaderFlagBits  = 1;
constexpr unsigned ApplicationProcessIdBits = 11;
constexpr unsigned PacketIdBits = VersionNumberBits + TypeBits + DataFieldHeaderFlagBits +
                                  ApplicationProcessIdBits;
static_assert(PacketIdBits == 16, "Packet ID is 16 bits");
static_assert(PacketIdBits % 8 == 0, "Packet ID is a whole number of bytes");


constexpr unsigned ApplicationProcessIdShift = 0;
constexpr unsigned DataFieldHeaderFlagShift  = ApplicationProcessIdShift + ApplicationProcessIdBits;
constexpr unsigned TypeShift                 = DataFieldHeaderFlagShift + DataFieldHeaderFlagBits;
constexpr unsigned VersionNumberShift        = TypeShift + TypeBits;

constexpr uint8_t VersionNumber = 0;   // "Version Number (=0)": the only version in use

enum class PacketType : uint8_t {
    TelemetrySourcePacket = 0,
    TelecommandPacket     = 1,
};

constexpr std::size_t PacketIdSize = octetsOf(PacketIdBits);

//Packet Sequence Control (16 bits): 
//TC: Sequence Flags, Sequence Count.   TM: Grouping Flags, Source Sequence Count.
constexpr unsigned SequenceFlagsBits = 2; //TC
constexpr unsigned SequenceCountBits = 14; //TC
constexpr unsigned GroupingFlagsBits = SequenceFlagsBits; //TM
constexpr unsigned SourceSequenceCountBits = SequenceCountBits; //TM
constexpr unsigned PacketSequenceControlBits = SequenceFlagsBits + SequenceCountBits;
static_assert(PacketSequenceControlBits == 16, "Packet Sequence Control is 16 bits");

static_assert(PacketSequenceControlBits % 8 == 0, "whole number of bytes");

constexpr unsigned SequenceCountShift       = 0;
constexpr unsigned SequenceFlagsShift       = SequenceCountShift + SequenceCountBits;
constexpr unsigned GroupingFlagsShift       = SequenceFlagsShift;
constexpr unsigned SourceSequenceCountShift = SequenceCountShift;

// Sequence Flags (TC) and Grouping Flags (TM) share the same values.
enum class SequenceFlags : uint8_t {
    ContinuationPacket = 0,   // 00
    FirstPacket        = 1,   // 01
    LastPacket         = 2,   // 10
    StandAlonePacket   = 3,   // 11
};

using GroupingFlags = SequenceFlags;

constexpr uint16_t MaxSourceSequenceCount = bitMask(SourceSequenceCountBits);  // the counter wraps to 0

constexpr std::size_t PacketSequenceControlSize = octetsOf(PacketSequenceControlBits);

//Packet Length (16 bits)
constexpr unsigned PacketLengthBits = 16;
static_assert(PacketLengthBits % 8 == 0, "whole number of bytes");
constexpr std::size_t PacketLengthSize = octetsOf(PacketLengthBits);

//Packet Header (48 bits): | Packet ID | Packet Sequence Control | Packet Length |
constexpr std::size_t PacketHeaderSize = PacketIdSize + PacketSequenceControlSize + PacketLengthSize;
static_assert(PacketHeaderSize == 6, "Packet Header is 48 bits");


// PACKET DATA FIELD of a TELECOMMAND PACKET :| Data Field Header | Application Data | Spare | Packet Error Control |

//TC Data Field Header:
// | CCSDS Secondary Header Flag | TC Packet PUS Version Number| Ack | Service Type | Service Subtype | Source ID (optional, n) | Spare (optional, n) |
constexpr unsigned CcsdsSecondaryHeaderFlagBits = 1;
constexpr unsigned TcPacketPusVersionNumberBits = 3;
constexpr unsigned AckBits                      = 4;
constexpr unsigned ServiceTypeBits              = 8;
constexpr unsigned ServiceSubtypeBits           = 8;

constexpr unsigned AckShift                      = 0;
constexpr unsigned TcPacketPusVersionNumberShift = AckShift + AckBits;
constexpr unsigned CcsdsSecondaryHeaderFlagShift = TcPacketPusVersionNumberShift + TcPacketPusVersionNumberBits;
static_assert(CcsdsSecondaryHeaderFlagBits + TcPacketPusVersionNumberBits + AckBits == 8,
              "flag, PUS version number and Ack share one byte");

constexpr bool    CcsdsSecondaryHeaderFlagValue = false;  // Boolean; 0 = "non-CCSDS defined secondary header"
constexpr uint8_t TcPacketPusVersionNumber      = 1;      // users of this Standard shall use version 1

// Ack: which success reports are requested. Failure reports are always generated; all zeros = none.
// The standard numbers bits from the left (Bit-0 is the most significant bit), so in the 4-bit
// Ack field: bit 0 (MSB) = execution success ... bit 3 (LSB) = acceptance.
constexpr uint8_t AckNone                  = 0x0;
constexpr uint8_t AckAcceptance            = 0x1;   // bit 3: acknowledge acceptance of the packet
constexpr uint8_t AckStartOfExecution      = 0x2;   // bit 2
constexpr uint8_t AckProgressOfExecution   = 0x4;   // bit 1
constexpr uint8_t AckExecutionSuccess      = 0x8;   // bit 0

constexpr unsigned TcDataFieldHeaderMandatoryBits =
    CcsdsSecondaryHeaderFlagBits + TcPacketPusVersionNumberBits + AckBits +
    ServiceTypeBits + ServiceSubtypeBits;
    
static_assert(TcDataFieldHeaderMandatoryBits == 24, "mandatory TC Data Field Header is 24 bits");
static_assert(TcDataFieldHeaderMandatoryBits % 8 == 0, "whole number of bytes");
constexpr std::size_t TcDataFieldHeaderMandatorySize = octetsOf(TcDataFieldHeaderMandatoryBits);  // 3

// Optional fields: presence and size are the mission's choice. Assumption below.
constexpr std::size_t SourceIdSize               = 1;   // this mission has an 8-bit Source ID
constexpr std::size_t TcDataFieldHeaderSpareSize = 0;   // already a whole number of bytes

constexpr std::size_t TcDataFieldHeaderSize =
    TcDataFieldHeaderMandatorySize + SourceIdSize + TcDataFieldHeaderSpareSize;   // 4 bytes

//Application Data: variable length. Its size is whatever remains in the Packet Data Field.
//Spare: pads the packet to a whole number of words. Mission word = one byte, so none is needed.
constexpr std::size_t PacketDataFieldSpareSize = 0;

constexpr std::size_t PacketErrorControlSize = 2; // error control 16 bits 

constexpr std::size_t MinTcSize =
    PacketHeaderSize + TcDataFieldHeaderSize + PacketErrorControlSize; // 12 bytes minimum
static_assert(MinTcSize == 12, "6 + 4 + 0 + 2 bytes");



// PACKET DATA FIELD of a TELEMETRY SOURCE PACKET : | Data Field Header | Source Data | Spare | Packet Error Control |


// TM Data Field Header
//   | Spare | TM Source Packet PUS Version Number  | Spare | Service Type  | Service Subtype  |
//| Packet Subcounter (optional, 8) | Destination ID (optional, n) | Time (optional, n) | Spare (optional, n) |
constexpr unsigned TmSpareHighBits                     = 1;
constexpr unsigned TmSourcePacketPusVersionNumberBits  = 3;
constexpr unsigned TmSpareLowBits                      = 4;
constexpr unsigned TmSourcePacketPusVersionNumberShift = TmSpareLowBits;
static_assert(TmSpareHighBits + TmSourcePacketPusVersionNumberBits + TmSpareLowBits == 8,
              "Spare, PUS version number and Spare share one byte");

constexpr uint8_t TmSourcePacketPusVersionNumber = 1;   // users of this Standard shall use version 1

constexpr unsigned TmDataFieldHeaderMandatoryBits =
    TmSpareHighBits + TmSourcePacketPusVersionNumberBits + TmSpareLowBits +
    ServiceTypeBits + ServiceSubtypeBits;
    
static_assert(TmDataFieldHeaderMandatoryBits == 24, "mandatory TM Data Field Header is 24 bits");
static_assert(TmDataFieldHeaderMandatoryBits % 8 == 0, "whole number of bytes");
constexpr std::size_t TmDataFieldHeaderMandatorySize = octetsOf(TmDataFieldHeaderMandatoryBits);  // 3

// Optional fields. Assumption: the extra byte in the exercise's TMs (the 00) is the 8-bit
// Packet Subcounter; the mission has a single destination, no Time field and no padding.
constexpr std::size_t PacketSubcounterSize       = 1;
constexpr std::size_t DestinationIdSize          = 0;
constexpr std::size_t TimeSize                   = 0;
constexpr std::size_t TmDataFieldHeaderSpareSize = 0;

constexpr std::size_t TmDataFieldHeaderSize =
    TmDataFieldHeaderMandatorySize + PacketSubcounterSize + DestinationIdSize + TimeSize +
    TmDataFieldHeaderSpareSize;                                               // 4 bytes

// ---- Source Data: variable. Spare: PacketDataFieldSpareSize (0). Packet Error Control: 16 bits
//      (optional in a TM; present in every TM of this mission, as in the example).

// ===========================================================================
// COMPILE-TIME CHECKS against the exercise example:  18 00 C0 01 00 05 | 19 11 01 00 | DE AD
// ===========================================================================
static_assert(extractField(0x1800, VersionNumberShift, VersionNumberBits) == VersionNumber);
static_assert(extractField(0x1800, TypeShift, TypeBits) == static_cast<uint16_t>(PacketType::TelecommandPacket));
static_assert(extractField(0x1800, DataFieldHeaderFlagShift, DataFieldHeaderFlagBits) == 1);
static_assert(extractField(0x1800, ApplicationProcessIdShift, ApplicationProcessIdBits) == 0);
static_assert(extractField(0xC001, SequenceFlagsShift, SequenceFlagsBits) ==
              static_cast<uint16_t>(SequenceFlags::StandAlonePacket));
static_assert(extractField(0xC001, SequenceCountShift, SequenceCountBits) == 1);
static_assert(extractField(0x19, CcsdsSecondaryHeaderFlagShift, CcsdsSecondaryHeaderFlagBits) ==
              static_cast<uint16_t>(CcsdsSecondaryHeaderFlagValue));
static_assert(extractField(0x19, TcPacketPusVersionNumberShift, TcPacketPusVersionNumberBits) ==
              TcPacketPusVersionNumber);
static_assert(extractField(0x19, AckShift, AckBits) == (AckAcceptance | AckExecutionSuccess));
static_assert(extractField(0x11, AckShift, AckBits) == AckAcceptance, "0001: acceptance only");
static_assert(extractField(0x18, AckShift, AckBits) == AckExecutionSuccess, "1000: execution success only");
static_assert(insertField(TmSourcePacketPusVersionNumber, TmSourcePacketPusVersionNumberShift,
                          TmSourcePacketPusVersionNumberBits) == 0x10);

}  // namespace pus