#ifndef CHECKSUM_H
#define CHECKSUM_H

#include <stddef.h>
#include <stdint.h>

uint8_t checksum8(
    const uint8_t *data,
    size_t length
);

#endif
