#include "profiling.h"

#include "pico/stdlib.h"

typedef struct {
    const char *name;

    uint32_t start_us;
    uint32_t count;
    uint32_t sum_us;
    uint32_t max_us;
} stopwatch_t;

static stopwatch_t stopwatches[PROFILING_MAX_STOPWATCHES];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (id >= PROFILING_MAX_STOPWATCHES) {
        return;
    }

    stopwatches[id] = (stopwatch_t){
        .name = name,
    };
}

void profiling_start(uint32_t id)
{
    if (id >= PROFILING_MAX_STOPWATCHES ||
        stopwatches[id].name == NULL) {
        return;
    }

    stopwatches[id].start_us = time_us_32();
}

void profiling_stop(uint32_t id)
{
    if (id >= PROFILING_MAX_STOPWATCHES ||
        stopwatches[id].name == NULL) {
        return;
    }

    stopwatch_t *sw = &stopwatches[id];

    uint32_t elapsed_us = time_us_32() - sw->start_us;

    sw->count++;
    sw->sum_us += elapsed_us;

    if (elapsed_us > sw->max_us) {
        sw->max_us = elapsed_us;
    }
}

bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (id >= PROFILING_MAX_STOPWATCHES ||
        stopwatches[id].name == NULL) {
        return false;
    }

    stopwatch_t *sw = &stopwatches[id];

    result->name = sw->name;
    result->count = sw->count;
    result->max_us = sw->max_us;

    if (sw->count != 0) {
        result->mean_us = (float)sw->sum_us / sw->count;
    } else {
        result->mean_us = 0.0f;
    }

    return true;
}

void profiling_reset(void)
{
    for (uint32_t id = 0; id < PROFILING_MAX_STOPWATCHES; id++) {
        stopwatches[id].count = 0;
        stopwatches[id].sum_us = 0;
        stopwatches[id].max_us = 0;
    }
}