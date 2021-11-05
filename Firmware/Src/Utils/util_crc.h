// #ifndef __CRC_H__
// #define __CRC_H__

#pragma once

#define DEFAULT_CRC32_INIT_VALUE	0xFFFFFFFF
#define DEFAULT_CRC16_INIT_VALUE	0xFFFF
// #define CRC32_POLYNOMIAL  0x04c11db7L      // Standard CRC-32 ppolynomial  reversed p =  0xEDB88320
#define CRC32_POLYNOMIAL  0xEDB88320L    
#define CRC16_POLYNOMIAL  0x8005

#ifdef __cplusplus
extern "C" {
#endif
uint32_t Crc32(uint32_t crc, uint8_t *data, uint32_t len);

uint16_t Crc16(uint16_t crc, uint8_t *data, uint16_t len, bool out_invert);

uint32_t Crc_Not(uint32_t crc_accum);

uint32_t Crc32_16bit(uint32_t crc_accum, uint16_t *  pCrcData, uint16_t   crcCount);

#ifdef __cplusplus
}
#endif

// #endif
