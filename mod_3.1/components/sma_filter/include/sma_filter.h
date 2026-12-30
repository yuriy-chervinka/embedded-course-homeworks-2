#pragma once

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define SMA_MAX_WINDOW_SIZE 32u

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    uint16_t buffer[SMA_MAX_WINDOW_SIZE];
    uint32_t sum;
    size_t window_size;
    size_t count;
    size_t head;
} sma_filter_t;

bool sma_filter_init(sma_filter_t *filter, size_t window_size);
uint16_t sma_filter_update(sma_filter_t *filter, uint16_t sample);

#ifdef __cplusplus
}
#endif
