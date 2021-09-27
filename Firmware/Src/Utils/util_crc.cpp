#include "stdint.h"
#include "util_crc.h"


#ifdef __cplusplus
extern "C" {
#endif

uint32_t Crc32(uint32_t crc, uint8_t *data, uint32_t len)
{
	uint8_t *buffer = data;
	crc = ~crc;
	while(len--)
	{
		crc = crc ^ (*buffer++ << 24);
		for( int bit = 0; bit < 8; bit++ )
		{
			if( crc & (1L << 31)) crc = (crc << 1) ^ CRC32_POLYNOMIAL;
			else crc = (crc << 1);
		}
	}
	return ~crc;
}

uint16_t Crc16(uint16_t crc, uint8_t *data, uint16_t len)
{
	uint8_t *buffer = data;
	crc = ~crc;
	while(len--)
	{
		crc = crc ^ (*buffer++ << 8);
		for( int bit = 0; bit < 8; bit++ )
		{
			if( crc & (1 << 15)) crc = (crc << 1) ^ CRC16_POLYNOMIAL;
			else crc = (crc << 1);
		}
	}
	return ~crc;
}

uint32_t Crc_Not(uint32_t crc_accum)
{
	return ~crc_accum;
}

//calculate CRC of 16bit-big-endian data-array by swapping to 8bit-little-endian
uint32_t Crc32_16bit(uint32_t crc_accum, uint16_t *pCrcData, uint16_t   crcCount)
{
    uint16_t j;
    uint8_t tempData[2] = {0};


    for ( j = 0; j < crcCount; j++ )
    {
        tempData[0] = ( (pCrcData[j]>>8) & 0xFF );
        tempData[1] = ( (pCrcData[j]   ) & 0xFF );

        crc_accum = Crc32(crc_accum, tempData, 2);
    }

    return crc_accum;
}

#ifdef __cplusplus
}
#endif

