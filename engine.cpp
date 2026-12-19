#include "engine.hpp"

#include <optional>

#include "tc_parser.hpp"
#include "tm_builder.hpp"

namespace pus {

namespace {

//Acceptance check of what the parser left open: does this application process offer this service?
//Returns the failure Code, or nothing if the telecommand is supported.
std::optional<TelecommandAcceptanceFailureCode> checkSupported(const TelecommandPacket& tc) {
    if (tc.serviceType != TestServiceType) {
        return TelecommandAcceptanceFailureCode::IllegalPacketType;
    }
    if (tc.serviceSubtype != PerformConnectionTest) {
        return TelecommandAcceptanceFailureCode::IllegalPacketSubtype;
    }
    if (!tc.applicationData.empty()) {   // TC(17,1) has no application data
        return TelecommandAcceptanceFailureCode::IllegalOrInconsistentApplicationData;
    }
    return std::nullopt;
}

}  // namespace


Bytes Engine::release(TelemetrySourcePacket tm) {
    tm.sourceSequenceCount = nextSourceSequenceCount_;
    nextSourceSequenceCount_ = static_cast<uint16_t>((nextSourceSequenceCount_ + 1) & MaxSourceSequenceCount);
    return serialiseTm(tm);
}

std::vector<Bytes> Engine::reject(uint16_t telecommandPacketId, uint16_t packetSequenceControl,
                                  TelecommandAcceptanceFailureCode code) {
    return { release(makeAcceptanceFailureReport(telecommandPacketId, packetSequenceControl, code)) };
}

std::vector<Bytes> Engine::handleTelecommand(const Bytes& raw) {
    const ParseResult parsed = parseTc(raw);
    if (!parsed.ok) {
        return reject(parsed.telecommandPacketId, parsed.packetSequenceControl, parsed.failure);
    }

    const TelecommandPacket& tc = parsed.tc;
    if (const auto failure = checkSupported(tc)) {
        return reject(parsed.telecommandPacketId, parsed.packetSequenceControl, *failure);
    }

    //Accepted. A success report is sent only if its Ack bit is set.
    std::vector<Bytes> telemetry;
    if ((tc.ack & AckAcceptance) != 0) {
        telemetry.push_back(release(makeAcceptanceSuccessReport(parsed.telecommandPacketId,
                                                                parsed.packetSequenceControl)));
    }

    //TC(17,1) Perform Connection Test: executed by answering with TM(17,2)
    telemetry.push_back(release(makeLinkConnectionReport()));

    if ((tc.ack & AckExecutionSuccess) != 0) {
        telemetry.push_back(release(makeExecutionSuccessReport(parsed.telecommandPacketId,
                                                               parsed.packetSequenceControl)));
    }
    return telemetry;
}

std::vector<Bytes> Engine::handleUndecodableInput() {
    return reject(0, 0, TelecommandAcceptanceFailureCode::UndecodableInput);
}

}  // namespace pus