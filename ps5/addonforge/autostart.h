/* Start WoW Forever once Battle.net has signed in. Battle.net ignores
 * "--exec=launch WoWF" while it is starting; it acts on the command when a
 * second Battle.net.exe hands it to the running, signed-in one. The sign-in is
 * read from Battle.net's own log. Plain C, so the host tests cover it. */
#ifndef FOREVER_AUTOSTART_H
#define FOREVER_AUTOSTART_H

#include <stddef.h>
#include <string.h>

#define AUTOSTART_LOG_NAME 64
#define AUTOSTART_SIGNED_IN "Logged into Battle.net successfully"

/* "wow=on" as a word of the setting's first line; anything else is off. */
static inline int autostart_enabled(const char *text)
{
    static const char on[] = "wow=on";
    while (*text && *text != '\r' && *text != '\n')
    {
        size_t length = strcspn(text, " \t\r\n");
        if (length == sizeof(on) - 1 && !memcmp(text, on, length)) return 1;
        text += length;
        text += strspn(text, " \t");
    }
    return 0;
}

struct autostart_log
{
    char name[AUTOSTART_LOG_NAME]; /* the newest log; the names sort by time */
    size_t matched;                /* of AUTOSTART_SIGNED_IN, across two reads */
};

/* 1 when name is a newer log than the one followed: read it from its start. */
static inline int autostart_log_newer(struct autostart_log *log, const char *name)
{
    if (strlen(name) >= sizeof(log->name) || strcmp(name, log->name) <= 0) return 0;
    strcpy(log->name, name);
    log->matched = 0;
    return 1;
}

/* 1 once the bytes read so far hold the sign-in line. "L" occurs only at the
 * start of the text, so a mismatch can restart at the current byte. */
static inline int autostart_log_signed_in(struct autostart_log *log, const char *data, size_t size)
{
    static const char line[] = AUTOSTART_SIGNED_IN;
    for (size_t i = 0; i < size; i++)
    {
        if (data[i] != line[log->matched]) log->matched = 0;
        if (data[i] == line[log->matched] && ++log->matched == sizeof(line) - 1)
        {
            log->matched = 0;
            return 1;
        }
    }
    return 0;
}

#endif
