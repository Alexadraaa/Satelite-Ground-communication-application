#include "tc_parser.hpp"

#include <algorithm>
#include <array>

#include "crc.hpp"

namespace pus {

namespace {

//Where each Data Field Header field starts, derived from the layout
constexpr std::size_t FlagVersionAckOffset = PacketHeaderSize;
constexpr std::size_t ServiceTypeOffset    = FlagVersionAckOffset +
    octetsOf(CcsdsSecondaryHeaderFlagBits + TcPacketPusVersionNumberBits + AckBits);
constexpr std::size_t ServiceSubtypeOffset = ServiceTypeOffset + octetsOf(ServiceTypeBits);
constexpr std::size_t SourceIdOffset       = ServiceSubtypeOffset + octetsOf(ServiceSubtypeBits);
static_assert(SourceIdOffset + SourceIdSize == PacketHeaderSize + TcDataFieldHeaderSize,
              "the Data Field Header fields must add up to TcDataFieldHeaderSize");

//two bytes, most significant byte first
uint16_t readWord(const Bytes& b, std::size_t i) {
    return static_cast<uint16_t>((b[i] << 8) | b[i + 1]);
}

ParseResult fail(ParseResult r, TelecommandAcceptanceFailureCode code) {
    r.ok = false;
    r.failure = code;
    return r;
}

}  // namespace

ParseResult parseTc(const Bytes& raw) {
    ParseResult r;

    //Telecommand Packet ID + Packet Sequence Control of whatever arrived (zero padded if shorter)
    std::array<uint8_t, PacketIdSize + PacketSequenceControlSize> reference{};
    std::copy_n(raw.begin(), std::min(raw.size(), reference.size()), reference.begin());
    r.telecommandPacketId   = static_cast<uint16_t>((reference[0] << 8) | reference[1]);
    r.packetSequenceControl = static_cast<uint16_t>((reference[2] << 8) | reference[3]);

    //Step 1: is it big enough to contain the fields read below?
    if (raw.size() < MinTcSize) {
        return fail(r, TelecommandAcceptanceFailureCode::IncompleteOrInvalidLengthPacket);
    }

    //Step 2: Packet ID
    const uint16_t packetId = readWord(raw, 0);
    r.tc.packetId = packetId;
    r.tc.versionNumber        = static_cast<uint8_t>(extractField(packetId, VersionNumberShift, VersionNumberBits));
    r.tc.type                 = static_cast<PacketType>(extractField(packetId, TypeShift, TypeBits));
    r.tc.dataFieldHeaderFlag  = extractField(packetId, DataFieldHeaderFlagShift, DataFieldHeaderFlagBits) != 0;
    r.tc.applicationProcessId = extractField(packetId, ApplicationProcessIdShift, ApplicationProcessIdBits);

    if (r.tc.versionNumber != VersionNumber) {
        return fail(r, TelecommandAcceptanceFailureCode::IllegalVersionNumber);
    }
    if (r.tc.type != PacketType::TelecommandPacket) {
        return fail(r, TelecommandAcceptanceFailureCode::NotATelecommandPacket);
    }
    if (!r.tc.dataFieldHeaderFlag) {
        return fail(r, TelecommandAcceptanceFailureCode::MissingDataFieldHeader);
    }

    //Step 3: Packet Sequence Control
    const uint16_t packetSequenceControl = readWord(raw, PacketIdSize);
    r.tc.packetSequenceControl = packetSequenceControl;
    r.tc.sequenceFlags = static_cast<SequenceFlags>(extractField(packetSequenceControl, SequenceFlagsShift, SequenceFlagsBits));
    r.tc.sequenceCount = extractField(packetSequenceControl, SequenceCountShift, SequenceCountBits);

    //Step 4: Packet Length = number of bytes after the Packet Header, minus 1
    r.tc.packetLength = readWord(raw, PacketIdSize + PacketSequenceControlSize);
    if (static_cast<std::size_t>(r.tc.packetLength) + 1 + PacketHeaderSize != raw.size()) {
        return fail(r, TelecommandAcceptanceFailureCode::IncompleteOrInvalidLengthPacket);
    }

    //Step 5: Data Field Header
    const uint8_t flagVersionAck = raw[FlagVersionAckOffset];
    r.tc.ccsdsSecondaryHeaderFlag = extractField(flagVersionAck, CcsdsSecondaryHeaderFlagShift, CcsdsSecondaryHeaderFlagBits) != 0;
    r.tc.tcPacketPusVersionNumber = static_cast<uint8_t>(extractField(flagVersionAck, TcPacketPusVersionNumberShift, TcPacketPusVersionNumberBits));
    r.tc.ack                      = static_cast<uint8_t>(extractField(flagVersionAck, AckShift, AckBits));
    r.tc.serviceType    = raw[ServiceTypeOffset];
    r.tc.serviceSubtype = raw[ServiceSubtypeOffset];
    r.tc.sourceId       = raw[SourceIdOffset];

    if (r.tc.ccsdsSecondaryHeaderFlag != CcsdsSecondaryHeaderFlagValue) {
        return fail(r, TelecommandAcceptanceFailureCode::IllegalCcsdsSecondaryHeaderFlag);
    }
    if (r.tc.tcPacketPusVersionNumber != TcPacketPusVersionNumber) {
        return fail(r, TelecommandAcceptanceFailureCode::IllegalTcPacketPusVersionNumber);
    }

    //Step 6: Packet Error Control = the last 2 bytes, computed over everything before them
    r.tc.packetErrorControl = readWord(raw, raw.size() - PacketErrorControlSize);
    if (r.tc.packetErrorControl != computePacketErrorControl(raw.data(), raw.size() - PacketErrorControlSize)) {
        return fail(r, TelecommandAcceptanceFailureCode::IncorrectChecksum);
    }

    //Step 7: Application Data = what lies between the Data Field Header and the Packet Error Control
    //(the spare is 0 bytes in this mission, so there is nothing to skip)
    r.tc.applicationData.assign(raw.begin() + static_cast<std::ptrdiff_t>(PacketHeaderSize + TcDataFieldHeaderSize),
                                raw.end() - static_cast<std::ptrdiff_t>(PacketErrorControlSize));

    r.ok = true;
    return r;
}

}  // namespace pus