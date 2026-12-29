#include "sma_filter.h"
#include <string.h>

bool sma_filter_init(sma_filter_t *filter, size_t window_size)
{
    if (filter == NULL || window_size == 0 || window_size > SMA_MAX_WINDOW_SIZE) {
        return false;
    }

    memset(filter->buffer, 0, sizeof(filter->buffer));
    filter->sum         = 0;
    filter->window_size = window_size;
    filter->count       = 0;
    filter->head        = 0;

    return true;
}

uint16_t sma_filter_update(sma_filter_t *filter, uint16_t sample)
{
    if (filter == NULL || filter->window_size == 0) {
        return sample;
    }

    // If buffer full, substract oldest value
    if (filter->count == filter->window_size) {
        filter->sum -= filter->buffer[filter->head];
    } else {
        filter->count++;
    }

    // Write new sample into circular buffer
    filter->buffer[filter->head] = sample;
    filter->sum += sample;

    filter->head = (filter->head + 1u) % filter->window_size;

    return (uint16_t)(filter->sum / filter->count);
}
