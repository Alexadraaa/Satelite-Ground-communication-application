//The satellite: reads telecommands as hexadecimal text, one per line, and prints the telemetry
//it answers with, also as hexadecimal text, each packet followed by what it is.
//
//  satellite telecommands.txt      reads the lines of a file
//  satellite                       reads the lines from standard input

#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

#include "engine.hpp"
#include "hex_io.hpp"

namespace {

//Column where the text after each packet starts. The longest packet we send, 17 bytes in brackets, is 52 characters.
constexpr int TextColumn = 54;

const char* failureCause(uint8_t code) {
    switch (static_cast<pus::TelecommandAcceptanceFailureCode>(code)) {
        case pus::TelecommandAcceptanceFailureCode::IllegalApid:                          return "illegal APID";
        case pus::TelecommandAcceptanceFailureCode::IncompleteOrInvalidLengthPacket:      return "incomplete or invalid length packet";
        case pus::TelecommandAcceptanceFailureCode::IncorrectChecksum:                    return "incorrect checksum";
        case pus::TelecommandAcceptanceFailureCode::IllegalPacketType:                    return "illegal packet type, unknown service";
        case pus::TelecommandAcceptanceFailureCode::IllegalPacketSubtype:                 return "illegal packet subtype";
        case pus::TelecommandAcceptanceFailureCode::IllegalOrInconsistentApplicationData: return "illegal or inconsistent application data";
        case pus::TelecommandAcceptanceFailureCode::IllegalVersionNumber:                 return "illegal version number";
        case pus::TelecommandAcceptanceFailureCode::NotATelecommandPacket:                return "not a telecommand packet";
        case pus::TelecommandAcceptanceFailureCode::MissingDataFieldHeader:               return "missing data field header";
        case pus::TelecommandAcceptanceFailureCode::IllegalTcPacketPusVersionNumber:      return "illegal TC packet PUS version number";
        case pus::TelecommandAcceptanceFailureCode::IllegalCcsdsSecondaryHeaderFlag:      return "illegal CCSDS secondary header flag";
        case pus::TelecommandAcceptanceFailureCode::UndecodableInput:                     return "undecodable input, not valid hexadecimal";
    }
    return "unknown cause";
}

//What a telemetry packet is, read from its Service Type and Service Subtype
std::string describe(const pus::Bytes& packet) {
    const std::size_t serviceTypeIndex =
        pus::PacketHeaderSize + pus::octetsOf(pus::TmSpareHighBits + pus::TmSourcePacketPusVersionNumberBits +
                                              pus::TmSpareLowBits);
    const uint8_t serviceType    = packet[serviceTypeIndex];
    const uint8_t serviceSubtype = packet[serviceTypeIndex + 1];

    if (serviceType == pus::TelecommandVerificationServiceType) {
        if (serviceSubtype == pus::TelecommandAcceptanceReportSuccess) {
            return "Acc Success TM_1_1 emitted";
        }
        if (serviceSubtype == pus::TelecommandExecutionReportSuccess) {
            return "Exe Success TM_1_7 emitted";
        }
        if (serviceSubtype == pus::TelecommandAcceptanceReportFailure) {
            //the Code is the last byte of the source data, just before the Packet Error Control
            const uint8_t code = packet[packet.size() - pus::PacketErrorControlSize - 1];
            return std::string("Acc Failure TM_1_2 emitted - ") + failureCause(code) +
                   " (code " + std::to_string(code) + ")";
        }
    }
    if (serviceType == pus::TestServiceType && serviceSubtype == pus::LinkConnectionReport) {
        return "Tm \"Link Connection Report\" TM_17_2 emitted";
    }
    return "Tm TM_" + std::to_string(serviceType) + "_" + std::to_string(serviceSubtype) + " emitted";
}

}  // namespace

int main(int argc, char* argv[]) {
    std::ifstream file;
    std::istream* input = &std::cin;
    if (argc > 1) {
        file.open(argv[1]);
        if (!file) {
            std::cerr << "cannot open " << argv[1] << '\n';
            return 1;
        }
        input = &file;
    }

    pus::Engine engine;
    std::string line;
    bool firstLine = true;
    while (std::getline(*input, line)) {
        //a file saved by some Windows editors starts with these three bytes (a UTF-8 byte order mark)
        if (firstLine && line.compare(0, 3, "\xEF\xBB\xBF") == 0) {
            line.erase(0, 3);
        }
        firstLine = false;

        if (pus::isBlankLine(line)) {
            continue;
        }

        const pus::HexParseResult hex = pus::parseHexLine(line);
        const std::vector<pus::Bytes> telemetry = hex.ok ? engine.handleTelecommand(hex.bytes)
                                                         : engine.handleUndecodableInput();
        for (const pus::Bytes& packet : telemetry) {
            std::cout << std::left << std::setw(TextColumn) << ("[" + pus::toHexString(packet) + "] ")
                      << "- " << describe(packet) << '\n';
        }
    }
    return 0;
}