#include "crc.hpp"

namespace pus {

uint16_t computePacketErrorControl(const uint8_t* /*data*/, std::size_t /*size*/) {
    return StubPacketErrorControl;
}

}  // namespace pus