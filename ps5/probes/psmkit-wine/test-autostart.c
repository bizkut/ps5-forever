/* Automatic WoW start: the setting, choosing Battle.net's log and finding the sign-in. */
#include <assert.h>
#include <stdio.h>
#include "../../addonforge/autostart.h"

int main(void)
{
    static const char before[] = "I [Main] Logging started\nI [BNLogin] LLogged in later\n";
    static const char line[] = "I [BNLogin] {Main} " AUTOSTART_SIGNED_IN ". |bnet=1\n";
    struct autostart_log log = {0};

    assert(autostart_enabled("wow=on"));
    assert(autostart_enabled("wow=on\r\n"));
    assert(autostart_enabled("later=1 \twow=on\n"));
    assert(!autostart_enabled(""));
    assert(!autostart_enabled("wow=off\n"));
    assert(!autostart_enabled("wow=only\n"));
    assert(!autostart_enabled("xwow=on\n"));
    assert(!autostart_enabled("wow=off\nwow=on\n"));

    assert(autostart_log_newer(&log, "battle.net-20261230T195849.433946.log"));
    assert(!autostart_log_newer(&log, "battle.net-20261230T195849.433946.log"));
    assert(!autostart_log_newer(&log, "battle.net-20261230T174835.148850.log"));
    assert(autostart_log_newer(&log, "battle.net-20261230T230357.423559.log"));
    assert(!strcmp(log.name, "battle.net-20261230T230357.423559.log"));
    assert(!autostart_log_newer(&log, "battle.net-20270101T000000.000000-a-name-that-does-not-fit-in-the-buffer.log"));

    assert(!autostart_log_signed_in(&log, before, sizeof(before) - 1));
    assert(autostart_log_signed_in(&log, line, sizeof(line) - 1));
    /* the log is read while it is written: any split must be found */
    for (size_t split = 0; split <= sizeof(line) - 1; split++)
    {
        int found = autostart_log_signed_in(&log, line, split);
        found += autostart_log_signed_in(&log, line + split, sizeof(line) - 1 - split);
        assert(found == 1);
    }
    /* half a line of an old log does not count for the next one */
    assert(!autostart_log_signed_in(&log, AUTOSTART_SIGNED_IN, 10));
    assert(autostart_log_newer(&log, "battle.net-20261231T000000.000000.log"));
    assert(!autostart_log_signed_in(&log, &AUTOSTART_SIGNED_IN[10], sizeof(AUTOSTART_SIGNED_IN) - 11));
    puts("autostart: PASS");
    return 0;
}
