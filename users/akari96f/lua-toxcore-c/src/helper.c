#include "helper.h"

#include <dlfcn.h>
#include <stdio.h>

void pushn(lua_State* L) { lua_pushnil(L); }
void pushi(lua_State* L, int v) { lua_pushinteger(L, v); }
void pushd(lua_State* L, double v) { lua_pushnumber(L, v); }
void pushb(lua_State* L, bool v) { lua_pushboolean(L, v); }
void pushs(lua_State* L, const char* v) { lua_pushstring(L, v); }
void pushc(lua_State* L, const char* v, size_t l) { lua_pushlstring(L, v, l); }
void pushf(lua_State* L, lua_CFunction fn) { lua_pushcfunction(L, fn); }
void field(lua_State* L, const char* name) { lua_setfield(L, -2, name); }

static const char *uppercaseChars = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
static const char *lowercaseChars = "abcdefghijklmnopqrstuvwxyz";
static int ablen = 26;

int generic_index(lua_State *L)
{
	const char* key = luaL_checkstring(L, 2);
	LuaMethod* methods = (LuaMethod*)lua_touserdata(L, lua_upvalueindex(1));

	// Wasteful. TODO: improve?
	char k2[strlen(key) * 2 + 1];
	strcpy(k2, key);

	int len = strlen(k2);
	for (int i = 1; i < len; i++)
	{
		for (int j = 0; j < ablen; j++)
		{
			if (k2[i] == uppercaseChars[j])
			{
				char tmp[strlen(k2) + 1 - i];
				strcpy(tmp, k2);
				strcpy(&k2[i+1], tmp);
				k2[i] = '_';
				k2[i+1] = lowercaseChars[j];
			}
		}
	}

	for (int i = 0; methods[i].name; i++) {
		if (strcmp(k2, methods[i].name) == 0) {
			lua_pushcfunction(L, methods[i].fn);
			return 1;
		}
	}

	pushn(L);
	return 1;
}
