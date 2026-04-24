#include "util_version.h"

extern "C" uint32_t __vectors_end__;

namespace utils {
namespace version {

constexpr uint32_t IMAGE_MAGIC_WORD = 0x20171103;

bool image_exists(uint32_t baseaddr) {
    return * reinterpret_cast<uint32_t *>(
        baseaddr + 
        reinterpret_cast<uint32_t>(&__vectors_end__) - 
        0x00000000 - 4) == IMAGE_MAGIC_WORD;
}

uint32_t image_version(uint32_t baseaddr) { 
    return * reinterpret_cast<uint32_t *>(
        baseaddr + 
        reinterpret_cast<uint32_t>(&__vectors_end__) - 
        0x00000000 - 8);
}
} // namespace version
} // namespace utils