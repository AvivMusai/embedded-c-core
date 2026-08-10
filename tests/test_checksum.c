#include <assert.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#include "checksum.h"

int main(void)
{
    uint8_t data_basic[] =
    {
        10U,
        20U,
        30U
    };

    uint8_t data_wraparound[] =
    {
        250U,
        10U
    };

    assert(checksum8(data_basic, 3U) == 60U);

    assert(checksum8(data_wraparound, 2U) == 4U);

    assert(checksum8(data_basic, 0U) == 0U);

    assert(checksum8(NULL, 3U) == 0U);

    printf("All checksum tests passed.\n");

    return 0;
}
