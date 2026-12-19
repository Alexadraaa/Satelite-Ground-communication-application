#include "tm_builder.hpp"

#include "crc.hpp"

namespace pus {

namespace {

//Source data of the verification reports: Telecommand Packet ID + Packet Sequence Control
TelemetrySourcePacket makeVerificationReport(uint8_t subtype, uint16_t telecommandPacketId,
                                             uint16_t packetSequenceControl) {
    TelemetrySourcePacket tm;
    tm.serviceType = TelecommandVerificationServiceType;
    tm.serviceSubtype = subtype;
    appendWord(tm.sourceData, telecommandPacketId);
    appendWord(tm.sourceData, packetSequenceControl);
    return tm;
}

}  // namespace


Bytes serialiseTm(const TelemetrySourcePacket& tm) {
    const std::size_t dataFieldSize = TmDataFieldHeaderSize + tm.sourceData.size() +
                                      PacketDataFieldSpareSize + PacketErrorControlSize;
    const std::size_t packetLength = dataFieldSize - 1;   // Packet Length = bytes in Packet Data Field - 1
    if (packetLength > bitMask(PacketLengthBits)) {
        return {};
    }

    Bytes out;
    out.reserve(PacketHeaderSize + dataFieldSize);

    //Packet Header
    const uint16_t packetId =
        insertField(VersionNumber, VersionNumberShift, VersionNumberBits) |
        insertField(static_cast<uint16_t>(PacketType::TelemetrySourcePacket), TypeShift, TypeBits) |
        insertField(1, DataFieldHeaderFlagShift, DataFieldHeaderFlagBits) |
        insertField(tm.applicationProcessId, ApplicationProcessIdShift, ApplicationProcessIdBits);
    const uint16_t packetSequenceControl =
        insertField(static_cast<uint16_t>(tm.groupingFlags), GroupingFlagsShift, GroupingFlagsBits) |
        insertField(tm.sourceSequenceCount, SourceSequenceCountShift, SourceSequenceCountBits);
    appendWord(out, packetId);
    appendWord(out, packetSequenceControl);
    appendWord(out, static_cast<uint16_t>(packetLength));

    //Data Field Header
    out.push_back(static_cast<uint8_t>(insertField(TmSourcePacketPusVersionNumber,
                                                   TmSourcePacketPusVersionNumberShift,
                                                   TmSourcePacketPusVersionNumberBits)));
    out.push_back(tm.serviceType);
    out.push_back(tm.serviceSubtype);
    out.push_back(tm.packetSubcounter);

    //Source Data (no Spare: PacketDataFieldSpareSize is 0)
    out.insert(out.end(), tm.sourceData.begin(), tm.sourceData.end());

    //Packet Error Control, calculated over everything before it
    appendWord(out, computePacketErrorControl(out.data(), out.size()));
    return out;
}


TelemetrySourcePacket makeAcceptanceSuccessReport(uint16_t telecommandPacketId,
                                                  uint16_t packetSequenceControl) {
    return makeVerificationReport(TelecommandAcceptanceReportSuccess,
                                  telecommandPacketId, packetSequenceControl);
}

TelemetrySourcePacket makeAcceptanceFailureReport(uint16_t telecommandPacketId,
                                                  uint16_t packetSequenceControl,
                                                  TelecommandAcceptanceFailureCode code) {
    TelemetrySourcePacket tm = makeVerificationReport(TelecommandAcceptanceReportFailure,
                                                      telecommandPacketId, packetSequenceControl);
    tm.sourceData.push_back(static_cast<uint8_t>(code));   // Code, no Parameters
    return tm;
}

TelemetrySourcePacket makeExecutionSuccessReport(uint16_t telecommandPacketId,
                                                   uint16_t packetSequenceControl) {
    return makeVerificationReport(TelecommandExecutionReportSuccess,
                                  telecommandPacketId, packetSequenceControl);
}

TelemetrySourcePacket makeLinkConnectionReport() {
    TelemetrySourcePacket tm;
    tm.serviceType = TestServiceType;
    tm.serviceSubtype = LinkConnectionReport;
    return tm;
}

}  // namespace pus