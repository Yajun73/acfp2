#pragma once

#include "util_ao.h"
#include "util_debug.h"
#include <stdint.h>
#include "app_vio.h"
#include "mcu_flash.h"


#define CDB_STATUS_IDLE 0x00
#define CDB_STATUS_CMD_COMPLETED_SUCCEED 0x01
#define CDB_STATUS_CMD_IN_PROGRESS 0x02
#define CDB_STATUS_CMD_FAILED 0x03 // bit 15-8: status, bit 7-0: fail reason

#define CDB_IDLE_MESSAGE_READY_FOR_HOST_CMD 0x01
#define CDB_CCS_MESSAGE_NO_SPECIFIC_MSG 0x01
#define CDB_CIP_MESSAGE_CMD_EXEC 0x03

#define CDB_CF_MESSAGE_CDB_LENGTH_ERR 1
#define CDB_CF_MESSAGE_UNKNOWN_CMD 2
#define CDB_CF_MESSAGE_CMD_CHECKING_ERR 3
#define CDB_CF_MESSAGE_CMD_CHECKING_TIMEOUT 4
#define CDB_CF_MESSAGE_CRC_ERR 5
#define CDB_CF_MESSAGE_PASSWORD_ERR 6
#define CDB_CF_MESSAGE_CMD_EXEC_ERR 0b10000 // 0x10

#define CDB_CMD_DECODE_OK 0
#define CDB_CMD_DECODE_ERR 1

#define CDB_LEN0_CRC_VAL    0x4a4a5a5a
#define CDB_CRC_MAX_LEN     500

namespace app {
namespace msa {
namespace cdb {



class CDB : public utils::ActiveObject {
  public:

    enum class CDB_STATUS : uint8_t { IDLE,
                                      CMD_COMPLETED_SUCCEED,
                                      CMD_IN_PROGRESS,
                                      CMD_FAILED };

    enum class CDB_IDLE_MESSAGE : uint8_t { READY_FOR_HOST_CMD = 0b01 };

    enum class CDB_CCS_MESSAGE : uint8_t { NO_SPECIFIC_MSG = 0b01 };

    enum class CDB_CIP_MESSAGE : uint8_t { CMD_CAPTURING = 0b01,
                                           CMD_CHECKING,
                                           CMD_EXEC };

    enum class CDB_CF_MESSAGE : uint8_t {
        CDB_LENGTH_ERR = 0b01,
        UNKNOWN_CMD,
        CMD_CHECKING_ERR,
        CMD_CHECKING_TIMEOUT,
        CRC_ERR,
        PASSWORD_ERR,
        CMD_EXEC_ERR = 0b10000
    };

    enum class CDB_CMD_CODE : uint16_t {
        ETH_STAT = 0x0F00,
        PCS_BIP = 0x0F01,
        HOST_FEC = 0x0F02,
        OH_CNT = 0x0F03,
        LLDP = 0x0F04,
        PRBS = 0x0F05,

        I2C2 = 0x1e01,
        SPI = 0x1e02,
        IMC = 0x1e03,
        APC = 0x1e04,
        TRACE_TONE = 0x1e05,
        CFG = 0x1e06,
        LOG = 0x1e07,
        UART = 0x1e08,
        VERSION = 0x1f01,
        DIN = 0x1f02,
        DOUT = 0x1f03,
        AIN = 0x1f04,
        AOUT = 0x1f05,
        FLASH = 0x1f06,
        DSP = 0x1f07,
        ABC = 0x1f08,
        LASER = 0x1f09,
        CDM = 0x1f0a,
        LTC = 0x1f0b,
        UPGRADE = 0x1f0c,
        ABC_MCU = 0x1f0d
    };

    static constexpr int CDB_BASEADDR = 0xAC00;
    static constexpr int CDB_SIZE = 0x400;
    static constexpr int CDB_INPROCESS = 0x0203;
    static constexpr int CDB_IDLE = 0x0001;

    static constexpr int CDB_STACKSIZE = 16 * 0x400; //7 * 128

    static constexpr bool CRC_EN = false;

    static bool within(uint16_t addr);
    static void write(uint16_t addr, uint16_t val);
    static uint16_t read(uint16_t addr);
    static void internal_write(uint16_t addr, uint16_t val);
    static void internal_write_uint64(uint16_t start_addr, uint64_t data, uint8_t endian);
    static void internal_write_uint48(uint16_t start_addr, uint64_t data, uint8_t endian);
    static void write_exponent_odcc(uint16_t addr, float val);
    static uint16_t internal_read(uint16_t addr);
    static uint32_t internal_read_uint32(uint16_t start_addr, uint8_t endian);
    static uint64_t internal_read_uint48(uint16_t start_addr, uint8_t endian);

    static void swap_big_endian_to_little(uint16_t addr, uint16_t len);
    void crc_insert();
    bool crc_check();

    void initialize();
    uint16_t breath_ticks(void) {return _breath_ticks;}
    CDB();
    static uint16_t _regs[CDB_SIZE];

  private:
  
    void cmdDecode(uint16_t val);

    void spin(void);

    int eth_stat();
    int pcs_bip();
    int host_fec();
    int oh_cnt();
    int lldp();
    int prbs();
    int log();
    uint16_t _breath_ticks = 0;

};

} // namespace cdb
} // namespace msa
} // namespace app


extern app::msa::cdb::CDB sys_cdb;  //sys_cdb

