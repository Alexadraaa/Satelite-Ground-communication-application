//Throwaway test driver for the telemetry builder: prints each packet as hex and compares it
//with the bytes it must produce.

#include <cstdio>
#include <string>

#include "tm_builder.hpp"

using namespace pus;

static std::string toHex(const Bytes& b) {
    std::string s;
    char buf[4];
    for (std::size_t i = 0; i < b.size(); ++i) {
        std::snprintf(buf, sizeof buf, "%02X", b[i]);
        if (i != 0) s += ' ';
        s += buf;
    }
    return s;
}

static int failures = 0;

static void run(const char* name, TelemetrySourcePacket tm, uint16_t count, const char* expected) {
    tm.sourceSequenceCount = count;
    const std::string got = toHex(serialiseTm(tm));
    const bool ok = (got == expected);
    if (!ok) ++failures;
    std::printf("%-28s %s   %s\n", name, got.c_str(), ok ? "OK" : "MISMATCH");
    if (!ok) std::printf("%-28s %s   (expected)\n", "", expected);
}

int main() {
    //The telecommand of the exercise example: Packet ID 18 00, Packet Sequence Control C0 01
    const uint16_t id  = 0x1800;
    const uint16_t psc = 0xC001;

    run("TM(1,1) acceptance",     makeAcceptanceSuccessReport(id, psc),  1,
        "08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD");
    run("TM(17,2) link report",   makeLinkConnectionReport(),            2,
        "08 00 C0 02 00 05 10 11 02 00 DE AD");
    run("TM(1,7) execution success", makeExecutionSuccessReport(id, psc), 3,
        "08 00 C0 03 00 09 10 01 07 00 18 00 C0 01 DE AD");
    run("TM(1,2) code 3",         makeAcceptanceFailureReport(id, psc,
                                      TelecommandAcceptanceFailureCode::IllegalPacketType), 4,
        "08 00 C0 04 00 0A 10 01 02 00 18 00 C0 01 03 DE AD");
    run("TM(1,2) code 1, zero ids", makeAcceptanceFailureReport(0, 0,
                                      TelecommandAcceptanceFailureCode::IncompleteOrInvalidLengthPacket), 5,
        "08 00 C0 05 00 0A 10 01 02 00 00 00 00 00 01 DE AD");
    run("count 16383 (maximum)",  makeLinkConnectionReport(),            MaxSourceSequenceCount,
        "08 00 FF FF 00 05 10 11 02 00 DE AD");
    run("count 16384 (cut to 14b)", makeLinkConnectionReport(),          16384,
        "08 00 C0 00 00 05 10 11 02 00 DE AD");

    TelemetrySourcePacket tooBig;
    tooBig.sourceData.assign(70000, 0);
    const bool refused = serialiseTm(tooBig).empty();
    if (!refused) ++failures;
    std::printf("%-28s %s\n", "70000 bytes of source data", refused ? "refused  OK" : "NOT REFUSED");

    std::printf("%s\n", failures == 0 ? "ALL OK" : "FAILURES");
    return failures == 0 ? 0 : 1;
}