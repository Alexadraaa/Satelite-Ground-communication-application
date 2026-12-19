//Conversion between hexadecimal text and bytes: the edges of the application.
//Everything between them works on bytes.

#pragma once

#include <string>

#include "PUS_layout.hpp"   // Bytes

namespace pus {

struct HexParseResult {
    bool  ok = false;
    Bytes bytes;   // valid only if ok
};

//True if the line holds nothing but spaces, tabs and line-end characters.
bool isBlankLine(const std::string& line);

//Hex text -> bytes. Accepted: digits 0-9 and A-F (uppercase), in groups separated by spaces or tabs
//every group has an even number of digits. Anything else makes ok false.
//A blank line has no bytes either, so ok is false for it too: callers skip it first with isBlankLine.
HexParseResult parseHexLine(const std::string& line);

//Bytes -> hex text: uppercase, two digits per byte, one space between bytes.
std::string toHexString(const Bytes& bytes);

}  // namespace pus