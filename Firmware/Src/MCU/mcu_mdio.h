#pragma once

#include "DioLib.h"
#include "MdLib.h"

namespace mcu {
namespace mdio {

static constexpr int MDIO_INT_PRIORITY = 1;
static const uint8_t COMMAND_ERROR_STATUS_OUT_OF_RANGE = 15;
static const uint8_t COMMAND_ERROR_STATUS_INCORRECT_VALUE = 14;
static const uint8_t COMMAND_ERROR_STATUS_COMMAND_NOT_VALID = 13;
static const uint8_t COMMAND_ERROR_STATUS_MDIO_WRITE_DONE_WHILE_MODULE_BUSY = 12;
static const uint8_t COMMAND_ERROR_STATUS_VENDOR_SPECIFIC_ERROR = 11;

static const uint8_t VENDOR_ERROR_DSP_NOT_READY = 1;
static const uint8_t VENDOR_ERROR_UPLOAD_INVALID_SIGNAL_SOURCE = 2;
static const uint8_t VENDOR_ERROR_UPLOAD_INVALID_UPLOAD_TYPE = 3;

// constexpr int MDIO_STATUS_ENDOF_WRITE_FRAME = 0x1 << 0;
// constexpr int MDIO_STATUS_ENDOF_ADDR_FRAME = 0x1 << 1;
// constexpr int MDIO_STATUS_ENDOF_RDINC_FRAME = 0x1 << 2;
// constexpr int MDIO_STATUS_ENDOF_READ_FRAME = 0x1 << 3;


class MDIO {
  public:
    static void Initialize(void);

};

} // namespace mdio
} // namespace mcu