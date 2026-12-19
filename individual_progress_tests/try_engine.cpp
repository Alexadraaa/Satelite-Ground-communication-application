//Throwaway test driver for the engine. Each case is a line of input text and the telemetry
//it must produce. A line that is not valid hex goes through the same path as in main.

#include <cstdio>
#include <string>
#include <vector>

#include "engine.hpp"
#include "hex_io.hpp"

using namespace pus;

static int mismatches = 0;

static std::vector<std::string> answer(Engine& engine, const std::string& line) {
    const HexParseResult hex = parseHexLine(line);
    const std::vector<Bytes> telemetry = hex.ok ? engine.handleTelecommand(hex.bytes)
                                                : engine.handleUndecodableInput();
    std::vector<std::string> text;
    for (const Bytes& packet : telemetry) text.push_back(toHexString(packet));
    return text;
}

static void run(Engine& engine, const char* name, const std::string& line,
                const std::vector<std::string>& expected) {
    const std::vector<std::string> got = answer(engine, line);
    const bool match = (got == expected);
    if (!match) ++mismatches;
    std::printf("%s%s\n", name, match ? "" : "   MISMATCH");
    for (const std::string& t : got) std::printf("    %s\n", t.c_str());
    if (!match) {
        std::printf("  expected:\n");
        for (const std::string& t : expected) std::printf("    %s\n", t.c_str());
    }
}

int main() {
    //Every case below uses a fresh engine, so its Source Sequence Count starts at 1.
    {   Engine e;
        run(e, "example (ack 1001)", "18 00 C0 01 00 05 19 11 01 00 DE AD",
            { "08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD",
              "08 00 C0 02 00 05 10 11 02 00 DE AD",
              "08 00 C0 03 00 09 10 01 07 00 18 00 C0 01 DE AD" });
        run(e, "same engine again: counts go on", "18 00 C0 02 00 05 19 11 01 00 DE AD",
            { "08 00 C0 04 00 09 10 01 01 00 18 00 C0 02 DE AD",
              "08 00 C0 05 00 05 10 11 02 00 DE AD",
              "08 00 C0 06 00 09 10 01 07 00 18 00 C0 02 DE AD" }); }
    {   Engine e;
        run(e, "ack 0000: only TM(17,2)", "18 00 C0 01 00 05 10 11 01 00 DE AD",
            { "08 00 C0 01 00 05 10 11 02 00 DE AD" }); }
    {   Engine e;
        run(e, "ack 0001: acceptance", "18 00 C0 01 00 05 11 11 01 00 DE AD",
            { "08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD",
              "08 00 C0 02 00 05 10 11 02 00 DE AD" }); }
    {   Engine e;
        run(e, "ack 1000: execution success", "18 00 C0 01 00 05 18 11 01 00 DE AD",
            { "08 00 C0 01 00 05 10 11 02 00 DE AD",
              "08 00 C0 02 00 09 10 01 07 00 18 00 C0 01 DE AD" }); }
    {   Engine e;
        run(e, "unknown service 5 (code 3)", "18 00 C0 01 00 05 19 05 01 00 DE AD",
            { "08 00 C0 01 00 0A 10 01 02 00 18 00 C0 01 03 DE AD" });
        run(e, "unknown subtype 5 (code 4)", "18 00 C0 02 00 05 19 11 05 00 DE AD",
            { "08 00 C0 02 00 0A 10 01 02 00 18 00 C0 02 04 DE AD" });
        run(e, "TC(17,1) with data (code 5)", "18 00 C0 03 00 07 19 11 01 00 AA BB DE AD",
            { "08 00 C0 03 00 0A 10 01 02 00 18 00 C0 03 05 DE AD" });
        run(e, "bad checksum (code 2)", "18 00 C0 04 00 05 19 11 01 00 00 00",
            { "08 00 C0 04 00 0A 10 01 02 00 18 00 C0 04 02 DE AD" });
        run(e, "too short (code 1)", "18 00 C0 05 00",
            { "08 00 C0 05 00 0A 10 01 02 00 18 00 C0 05 01 DE AD" });
        run(e, "wrong version (code 6)", "38 00 C0 06 00 05 19 11 01 00 DE AD",
            { "08 00 C0 06 00 0A 10 01 02 00 38 00 C0 06 06 DE AD" });
        run(e, "not hex (code 11)", "18 00 ZZ 01",
            { "08 00 C0 07 00 0A 10 01 02 00 00 00 00 00 0B DE AD" });
        run(e, "lowercase hex (code 11)", "18 00 c0 01 00 05 19 11 01 00 de ad",
            { "08 00 C0 08 00 0A 10 01 02 00 00 00 00 00 0B DE AD" }); }

    //The Source Sequence Count is 14 bits: after 16383 it goes back to 0
    {   Engine e;
        const std::string tc = "18 00 C0 01 00 05 10 11 01 00 DE AD";   // ack 0000: one TM per telecommand
        std::vector<std::string> counts;
        for (int i = 0; i < 16386; ++i) {
            const std::vector<std::string> t = answer(e, tc);
            if (i == 0 || i == 16382 || i == 16383 || i == 16384 || i == 16385) {
                counts.push_back(t[0].substr(6, 5));   // the two Packet Sequence Control bytes
            }
        }
        const std::vector<std::string> expected = { "C0 01", "FF FF", "C0 00", "C0 01", "C0 02" };
        const bool match = (counts == expected);
        if (!match) ++mismatches;
        std::printf("count wraps: packets 1, 16383, 16384, 16385, 16386 carry:%s\n    ", match ? "" : "   MISMATCH");
        for (const std::string& c : counts) std::printf("%s | ", c.c_str());
        std::printf("\n"); }

    std::printf("%s\n", mismatches == 0 ? "ALL OK" : "FAILURES");
    return mismatches == 0 ? 0 : 1;
}