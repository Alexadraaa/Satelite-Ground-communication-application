#include "hex_io.hpp"

namespace pus {

namespace {

//'\r' is included so that a line read from a file with Windows line endings is still valid
bool isSeparator(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

//Value of an uppercase hex digit, or -1 if the character is not one
int hexDigitValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

}  // namespace


bool isBlankLine(const std::string& line) {
    for (char c : line) {
        if (!isSeparator(c)) return false;
    }
    return true;
}

HexParseResult parseHexLine(const std::string& line) {
    HexParseResult result;
    Bytes bytes;

    std::size_t i = 0;
    while (i < line.size()) {
        if (isSeparator(line[i])) {
            ++i;
            continue;
        }
        //a group of characters up to the next separator
        const std::size_t start = i;
        while (i < line.size() && !isSeparator(line[i])) ++i;
        if ((i - start) % 2 != 0) return result;   // odd number of digits

        for (std::size_t k = start; k < i; k += 2) {
            const int high = hexDigitValue(line[k]);
            const int low  = hexDigitValue(line[k + 1]);
            if (high < 0 || low < 0) return result;
            bytes.push_back(static_cast<uint8_t>((high << 4) | low));
        }
    }

    if (bytes.empty()) return result;   // nothing to decode
    result.ok = true;
    result.bytes = bytes;
    return result;
}

std::string toHexString(const Bytes& bytes) {
    static const char digits[] = "0123456789ABCDEF";
    std::string text;
    text.reserve(bytes.size() * 3);
    for (std::size_t i = 0; i < bytes.size(); ++i) {
        if (i != 0) text += ' ';
        text += digits[bytes[i] >> 4];
        text += digits[bytes[i] & 0x0F];
    }
    return text;
}

}  // namespace pus