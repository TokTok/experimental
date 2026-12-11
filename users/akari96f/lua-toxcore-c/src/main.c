#include "main.h"

#include "helper.h"

#include "tox_log_level.h"
#include "tox_options.h"
#include "tox.h"

#include <dlfcn.h>
#include <unistd.h>

int msleep(lua_State *L)
{
	int ms = (int)luaL_checkinteger(L, 1);

#ifdef _WIN32
	Sleep(ms);
#else
	usleep(ms * 1000);
#endif

	return 0;
}

int luaopen(lua_State *L)
{
	lua_newtable(L);

	main_tox_log_level(L);
	main_tox_options(L);
	main_tox(L);

	FUNC(msleep);

	return 1;
}

// the correct names
int luaopen_liblua_toxcore_c(lua_State *L)
{
	return luaopen(L);
}
int luaopen_lua_toxcore_c(lua_State *L)
{
	return luaopen(L);
}
int luaopen_toxcore_c(lua_State *L)
{
	return luaopen(L);
}

// old names
int luaopen_libluatoxcore(lua_State *L)
{
	return luaopen(L);
}
int luaopen_libtoxcore(lua_State *L)
{
	return luaopen(L);
}
int luaopen_toxcore(lua_State *L)
{
	return luaopen(L);
}


// bad/"illegal" namings that one might use
int luaopen_libtoxcore_lua(lua_State *L)
{
	return luaopen(L);
}
int luaopen_toxcore_lua(lua_State *L)
{
	return luaopen(L);
}
