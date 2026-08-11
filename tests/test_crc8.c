#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "crc8.h"

int main(void)
{
    uint8_t data_single[] =
    {
        250U
    };

    uint8_t data_pair[] =
    {
        250U,
        10U
    };

    assert(crc8(data_single, 1U) == 232U);

    assert(crc8(data_pair, 2U) == 160U);

    assert(crc8(data_pair, 0U) == 0U);

    assert(crc8(NULL, 2U) == 0U);

    printf("All CRC-8 tests passed.\n");

    return 0;
}
