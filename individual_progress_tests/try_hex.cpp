//Throwaway test driver for the hex conversion.
//Each case prints OK / FAIL for the parse, followed by the bytes it produced, and
//MISMATCH is added if the outcome is not the one expected.

#include <cstdio>
#include <string>

#include "hex_io.hpp"

using namespace pus;

static int mismatches = 0;

static void run(const char* name, const std::string& line, bool expectedOk, const char* expectedHex) {
    const HexParseResult r = parseHexLine(line);
    const std::string hex = r.ok ? toHexString(r.bytes) : "";
    const bool match = (r.ok == expectedOk) && (hex == expectedHex);
    if (!match) ++mismatches;
    std::printf("%-30s %-4s %-37s %s\n", name, r.ok ? "OK" : "FAIL", hex.c_str(),
                match ? "" : "MISMATCH");
}

int main() {
    run("example",                  "18 00 C0 01 00 05 19 11 01 00 DE AD", true,  "18 00 C0 01 00 05 19 11 01 00 DE AD");
    run("tabs and double spaces",   "18\t00  C0 01",                      true,  "18 00 C0 01");
    run("no spaces",                "1800C001",                           true,  "18 00 C0 01");
    run("space-free and spaced",    "1800 C0 01",                         true,  "18 00 C0 01");
    run("leading/trailing spaces",  "  18 00  ",                          true,  "18 00");
    run("Windows line end (\\r)",   "18 00 C0 01\r",                      true,  "18 00 C0 01");
    run("lowercase",                "18 00 c0 01",                        false, "");
    run("0x prefix",                "0x18 0x00",                          false, "");
    run("odd group (1 digit)",      "18 0",                               false, "");
    run("digit pair split by space", "1 80",                              false, "");
    run("not hex (ZZ)",             "18 ZZ 01",                           false, "");
    run("punctuation",              "18,00",                              false, "");
    run("empty line",               "",                                   false, "");
    run("only spaces",              "   \t ",                             false, "");

    std::printf("isBlankLine: \"\"=%d \"  \\t\"=%d \"\\r\"=%d \"18\"=%d (expected 1 1 1 0)\n",
                isBlankLine(""), isBlankLine("  \t"), isBlankLine("\r"), isBlankLine("18"));

    //bytes -> text -> bytes gives the same bytes back
    Bytes all;
    for (int v = 0; v < 256; ++v) all.push_back(static_cast<uint8_t>(v));
    const HexParseResult back = parseHexLine(toHexString(all));
    const bool roundTrip = back.ok && back.bytes == all;
    if (!roundTrip) ++mismatches;
    std::printf("round trip of all 256 values: %s\n", roundTrip ? "OK" : "MISMATCH");

    std::printf("%s\n", mismatches == 0 ? "ALL OK" : "FAILURES");
    return mismatches == 0 ? 0 : 1;
}