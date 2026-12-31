/*
 * launcher.*: feature detection, so a script can run on stock firmware
 * (where `launcher` doesn't exist at all) and on this one. See
 * rt_api_launcher.h for RT_LAUNCHER_VERSION.
 */
#include "rt_api_launcher.h"
#include "rt.h"
#include "rt_port.h"

#include "lauxlib.h"

#include <stdbool.h>
#include <string.h>

/* The features this firmware has. An unlisted name is simply not found
 * below, so launcher.has() returns false for it. "disk" depends on the
 * moment: true only while the FAT volume is mounted. */
static const char *const FEATURES[] = {"draw", "ring", "audio", "usbaudio", "midiin", "pagenames", "fineturns"};
#define NUM_FEATURES (sizeof FEATURES / sizeof FEATURES[0])

static int l_launcher_has(lua_State *L)
{
    const char *name = luaL_checkstring(L, 1);
    if (strcmp(name, "disk") == 0) {
        lua_pushboolean(L, rt_port_disk_available());
        return 1;
    }
    for (size_t i = 0; i < NUM_FEATURES; i++) {
        if (strcmp(FEATURES[i], name) == 0) {
            lua_pushboolean(L, 1);
            return 1;
        }
    }
    lua_pushboolean(L, 0);
    return 1;
}

static bool g_fine_turns;

bool rt_fine_turns(void)
{
    return g_fine_turns;
}

/* launcher.fineTurns([on]) -> bool: switches fine steps on or off, if given,
 * and returns whether they're on. */
static int l_launcher_fine_turns(lua_State *L)
{
    if (!lua_isnoneornil(L, 1)) {
        luaL_checktype(L, 1, LUA_TBOOLEAN);
        g_fine_turns = lua_toboolean(L, 1);
    }
    lua_pushboolean(L, g_fine_turns);
    return 1;
}

void rt_api_launcher_open(lua_State *L)
{
    g_fine_turns = false; /* each script asks for itself */
    lua_newtable(L);
    lua_pushcfunction(L, l_launcher_fine_turns);
    lua_setfield(L, -2, "fineTurns");
    lua_pushstring(L, RT_LAUNCHER_VERSION);
    lua_setfield(L, -2, "version");
    lua_pushcfunction(L, l_launcher_has);
    lua_setfield(L, -2, "has");
    lua_setglobal(L, "launcher");
}
