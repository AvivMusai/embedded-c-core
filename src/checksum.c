#include <stddef.h>

#include "checksum.h"

uint8_t checksum8(
    const uint8_t *data,
    size_t length
)
{
    uint8_t checksum = 0U;
    size_t index;

    if (data == NULL)
    {
        return 0U;
    }

    for (index = 0U; index < length; index++)
    {
        checksum = (uint8_t)(checksum + data[index]);
    }

    return checksum;
}
