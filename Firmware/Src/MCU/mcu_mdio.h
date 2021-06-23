/*********************************************************************
*    _   _            _____  _           _              _            *
*   | \ | |          |  __ \| |         | |            (_)           *
*   |  \| | ___  ___ | |__) | |__   ___ | |_ ___  _ __  _  ___ ___   *
*   | . ` |/ _ \/ _ \|  ___/| '_ \ / _ \| __/ _ \| '_ \| |/ __/ __|  *
*   | |\  |  __/ (_) | |    | | | | (_) | || (_) | | | | | (__\__ \  *
*   |_| \_|\___|\___/|_|    |_| |_|\___/ \__\___/|_| |_|_|\___|___/  *
*                                                                    *
**********************************************************************
*                                                                    *
*                 (c) 2018 NeoPhotonics Copyright                    *
*                        www.neophotonics.com                        *
*                                                                    *
**********************************************************************
*                                                                    *
* All rights reserved.                                               *
*                                                                    *
* The source code contained or described herein and all documents    *
* related to the source code ("Material") are owned by NeoPhotonics  *
* or its suppliers or licensors. Title to the Material remains with  *
* NeoPhotonics or its suppliers and licensors. The Material may      *
* contain trade secrets and proprietary and confidential information *
* of NeoPhotonics and its suppliers and licensors, and is protected  *
* by worldwide copyright and trade secret laws and treaty provisions.*
* No part of the Material may be used, copied, reproduced, modified, *
* published, uploaded, posted, transmitted, distributed, or          *
* disclosed in any way without NeoPhotonics's prior express written  *
* permission. No license under any patent, copyright, trade secret   *
* or other NeoPhotonics intellectual property right is granted to or *
* conferred upon you by disclosure or delivery of the Materials,     *
* either expressly, by implication, inducement, estoppel or          *
* otherwise. Any license under such NeoPhotonics intellectual        *
* property rights must be express and approved by NeoPhotonics in    *
* writing.                                                           *
*                                                                    *
**********************************************************************

-------------------------- END-OF-HEADER -----------------------------

*/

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