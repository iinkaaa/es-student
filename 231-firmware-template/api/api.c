
#include "api.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <errno.h>

#include "pico/stdlib.h"
#include "device.h"
#include "profiling.h"
#include "led-task.h"
#include "button-task.h"
#include "pi-task.h"

#define CALC_PI_TERMS 1000000

typedef struct
{
    const char *name;
    const char *help;
    void (*callback)(const command_t *command);
} api_command_t;

static bool parse_u32(const char *text, uint32_t *value)
{
    if (text == NULL || *text == '\0')
    {
        return false;
    }

    for (const char *p = text; *p != '\0'; p++)
    {
        if (*p < '0' || *p > '9')
        {
            return false;
        }
    }

    char *end;
    errno = 0;

    unsigned long number = strtoul(text, &end, 10);

    if (errno == ERANGE || *end != '\0' || number > UINT32_MAX)
    {
        return false;
    }

    *value = (uint32_t)number;

    return true;
}

static void cmd_pi_start(const command_t *command)
{
    uint32_t terms = CALC_PI_TERMS;

    if (command->argc > 1) {
        printf("error: usage pi_start [terms]\n");
        return;
    }

    if (command->argc == 1) {
        if (!parse_u32(command->argv[0], &terms)) {
            printf("error: usage pi_start [terms]\n");
            return;
        }
    }

    if (terms == 0) {
        printf("error: terms must be greater than zero\n");
        return;
    }

    if (!pi_task_start(terms)) {
        printf("error: pi is busy\n");
        return;
    }

    printf("pi: started, %u terms\n", (unsigned)terms);
}

static void cmd_pi(const command_t *command)
{
    if (command->argc != 0) {
        printf("error: usage pi\n");
        return;
    }

    double result;
    uint64_t time_ms;

    switch (pi_task_get_result(&result, &time_ms)) {
    case PI_STATE_NOT_STARTED:
        printf("pi: not started\n");
        break;

    case PI_STATE_RUNNING:
        printf("pi: running\n");
        break;

    case PI_STATE_READY:
        printf("pi: %.9f in %llu ms\n",
               result,
               (unsigned long long)time_ms);
        break;
    }
}

static void cmd_info(const command_t *command)
{
    if (command->argc != 0) {
        printf("error: usage info\n");
        return;
    }

    device_info_t info;

    device_get_info(&info);

    printf("name: %s\n", DEVICE_NAME);
    printf("version: %s\n", FIRMWARE_VERSION);
    printf("project: %s\n", DEVICE_PROJECT);
    printf("repo: %s\n", DEVICE_REPO);
    printf("board: %s\n", info.board);
    printf("serial: %s\n", info.serial);

    printf("chip: manufacturer 0x%03x, part 0x%04x, revision %u\n",
           (unsigned)info.manufacturer,
           (unsigned)info.part,
           (unsigned)info.revision);

    printf("pico-sdk: %s\n", info.sdk_version);
}

static void cmd_uptime(const command_t *command)
{
    if (command->argc != 0)
    {
        printf("error: usage uptime\n");
        return;
    }

    printf("uptime: %llu ms\n",
           (unsigned long long)(time_us_64() / 1000));
}

static void cmd_profiling(const command_t *command)
{
    if (command->argc != 0) {
        printf("error: usage profiling\n");
        return;
    }

    profiling_result_t result;

    for (uint32_t id = 0; id < PROFILING_MAX_STOPWATCHES; id++) {
        if (profiling_get(id, &result)) {
            printf("%-10s count %-10u mean %.2f us  max %u us\n",
                   result.name,
                   (unsigned)result.count,
                   result.mean_us,
                   (unsigned)result.max_us);
        }
    }
}

static void cmd_profiling_reset(const command_t *command)
{
    if (command->argc != 0) {
        printf("error: usage profiling_reset\n");
        return;
    }

    profiling_reset();

    printf("profiling reset\n");
}

static void print_led_state(void)
{
    const char *state = "off";

    switch (led_task_get_state())
    {
        case LED_STATE_OFF:
            state = "off";
            break;

        case LED_STATE_ON:
            state = "on";
            break;

        case LED_STATE_BLINK:
            state = "blink";
            break;
    }

    printf("led: %s, period %u ms\n",
           state,
           (unsigned)led_task_get_period_ms());
}

static void cmd_led_enable(const command_t *command)
{
    if (command->argc != 0)
    {
        printf("error: usage led_enable\n");
        return;
    }

    led_task_set_state(LED_STATE_ON);
    print_led_state();
}

static void cmd_led_disable(const command_t *command)
{
    if (command->argc != 0)
    {
        printf("error: usage led_disable\n");
        return;
    }

    led_task_set_state(LED_STATE_OFF);
    print_led_state();
}

static void cmd_led_blink(const command_t *command)
{
    if (command->argc != 0)
    {
        printf("error: usage led_blink\n");
        return;
    }

    led_task_set_state(LED_STATE_BLINK);
    print_led_state();
}

static void cmd_led_period(const command_t *command)
{
    uint32_t period_ms;

    if (command->argc != 1 ||
        !parse_u32(command->argv[0], &period_ms))
    {
        printf("error: usage led_period <period_ms>\n");
        return;
    }

    if (!led_task_set_period_ms(period_ms))
    {
        printf("error: period_ms must be greater than 0\n");
        return;
    }

    print_led_state();
}

static void cmd_button(const command_t *command)
{
    if (command->argc != 0)
    {
        printf("error: usage button\n");
        return;
    }

    printf("button: %s, presses %u\n",
           button_task_is_pressed() ? "pressed" : "released",
           (unsigned)button_task_get_press_count());
}

static const api_command_t commands[] = {
    { "info", "device passport", cmd_info },
    { "uptime", "time since reset", cmd_uptime },
    { "pi_start", "start pi calculation: pi_start [terms]", cmd_pi_start },
    { "pi", "pi calculation result", cmd_pi },
    { "profiling", "stopwatch statistics", cmd_profiling },
    { "profiling_reset", "reset stopwatch statistics", cmd_profiling_reset },
    { "led_enable", "turn LED on", cmd_led_enable },
    { "led_disable", "turn LED off", cmd_led_disable },
    { "led_blink", "blink LED", cmd_led_blink },
    { "led_period", "set LED period: led_period <period_ms>", cmd_led_period },
    { "button", "button state and press count", cmd_button },
};

static const uint command_count =
    sizeof(commands) / sizeof(commands[0]);

void api_handle(const command_t *command)
{
    if (command == NULL)
    {
        return;
    }

    if (command->truncated)
    {
        printf("error: command longer than 63 characters or 4 arguments\n");
        return;
    }

    if (command->name == NULL)
    {
        return;
    }

    if (strcmp(command->name, "help") == 0)
    {
        if (command->argc != 0)
        {
            printf("error: usage help\n");
            return;
        }

        printf("%-16s %s\n", "help", "list of commands");

        for (uint i = 0; i < command_count; i++)
        {
            printf("%-16s %s\n",
                   commands[i].name,
                   commands[i].help);
        }

        return;
    }

    for (uint i = 0; i < command_count; i++)
    {
        if (strcmp(command->name, commands[i].name) == 0)
        {
            commands[i].callback(command);
            return;
        }
    }

    printf("error: unknown command '%s', try help\n",
           command->name);
}