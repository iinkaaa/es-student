#include "pi-task.h"

#include "pico/stdlib.h"

// Один член ряда: 585 тактов при 125 МГц — около 4,68 мкс.
// 100 членов: 100 * 4,68 = 468 мкс, меньше 0,5 мс.
#define PI_TERMS_PER_CALL 100

static pi_state_t pi_state = PI_STATE_NOT_STARTED;

static uint32_t pi_terms;
static uint32_t pi_k;

static double pi_sum;
static double pi_sign;

static double pi_result;

static uint64_t pi_start_us;
static uint64_t pi_end_us;

bool pi_task_start(uint32_t terms)
{
    if (pi_state == PI_STATE_RUNNING || terms == 0) {
        return false;
    }

    pi_terms = terms;
    pi_k = 0;
    pi_sum = 0.0;
    pi_sign = 1.0;

    pi_start_us = time_us_64();

    pi_state = PI_STATE_RUNNING;

    return true;
}

void pi_task_handle(void)
{
    if (pi_state != PI_STATE_RUNNING) {
        return;
    }

    uint32_t end = pi_k + PI_TERMS_PER_CALL;

    // Проверяем переполнение и конец ряда
    if (end < pi_k || end > pi_terms) {
        end = pi_terms;
    }

    for (; pi_k < end; pi_k++) {
        pi_sum += pi_sign / (2.0 * pi_k + 1.0);
        pi_sign = -pi_sign;
    }

    if (pi_k == pi_terms) {
        pi_result = pi_sum * 4.0;
        pi_end_us = time_us_64();

        pi_state = PI_STATE_READY;
    }
}

pi_state_t pi_task_get_result(double *result, uint64_t *time_ms)
{
    if (pi_state == PI_STATE_READY) {
        *result = pi_result;
        *time_ms = (pi_end_us - pi_start_us) / 1000;
    }

    return pi_state;
}