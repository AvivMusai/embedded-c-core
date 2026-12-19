#include <stdio.h>
#include <string.h>

#include "command_parser.h"
#include "device_fsm.h"

/* Names in the log match the enum values in device_fsm.h. */
static const char *const states[] = {
    [DEVICE_STATE_OFF] = "OFF",
    [DEVICE_STATE_IDLE] = "IDLE",
    [DEVICE_STATE_RUNNING] = "RUNNING",
    [DEVICE_STATE_ERROR] = "ERROR"
};

static const char *const events[] = {
    [DEVICE_EVENT_POWER_ON] = "POWER_ON",
    [DEVICE_EVENT_POWER_OFF] = "POWER_OFF",
    [DEVICE_EVENT_START] = "START",
    [DEVICE_EVENT_STOP] = "STOP",
    [DEVICE_EVENT_FAULT] = "FAULT",
    [DEVICE_EVENT_RESET] = "RESET"
};

static bool read_event(char *line, device_event_t *event)
{
    parsed_command_t cmd;
    if (!command_parser_parse(line, &cmd) || cmd.argument_count != 0U)
    {
        return false;
    }

    for (size_t i = 0; i < sizeof(events) / sizeof(events[0]); i++)
    {
        if (strcmp(cmd.command, events[i]) == 0)
        {
            *event = (device_event_t)i;
            return true;
        }
    }
    return false;
}

static bool record_run(FILE *log)
{
    device_fsm_t fsm;
    device_fsm_init(&fsm);
    if (fprintf(log, "step,event_name,state_before,state_after,accepted\n") < 0)
    {
        return false;
    }

    char line[128];
    unsigned step = 0;
    while (fgets(line, sizeof(line), stdin) != NULL)
    {
        step++;
        device_event_t event;
        if (strlen(line) > 126U || !read_event(line, &event))
        {
            fprintf(stderr, "Invalid input on line %u. Expected one known event.\n", step);
            return false;
        }

        device_state_t before = device_fsm_get_state(&fsm);
        bool accepted = device_fsm_handle_event(&fsm, event);
        device_state_t after = device_fsm_get_state(&fsm);

        if (fprintf(log, "%u,%s,%s,%s,%d\n", step, events[event],
                    states[before], states[after], accepted) < 0)
        {
            return false;
        }
    }
    return !ferror(stdin) && step > 0U;
}

int main(int argc, char **argv)
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: device_log NEW_LOG.csv < demo/commands.txt\n");
        return 1;
    }
    FILE *log = fopen(argv[1], "wx");
    if (log == NULL)
    {
        perror(argv[1]);
        return 1;
    }
    bool ok = record_run(log);
    if (fclose(log) != 0 || !ok)
    {
        fprintf(stderr, "Cannot complete log. Check input and file permissions.\n");
        return 1;
    }
    return 0;
}
