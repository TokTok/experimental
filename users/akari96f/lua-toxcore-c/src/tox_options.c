#include "tox_options.h"

#include <lualib.h>
#include <lauxlib.h>

#include <tox/tox.h>
#include <stdlib.h>

#include "helper.h"
#include "tox.h"

#define OPT(); Tox_Options *opt = *((Tox_Options **)luaL_checkudata(L, 1, "Tox_Options"));

ENUMSTR(proxy_type);
ENUMSTR(savedata_type);

// TODO: more options

int get_savedata_type(lua_State *L)
{
	OPT();
	pushi(L, (int)tox_options_get_savedata_type(opt));
	return 1;
}

int set_savedata_type(lua_State *L)
{
	OPT();
	tox_options_set_savedata_type(opt, luaL_checkinteger(L, 2));
	return 0;
}

int get_savedata_data(lua_State *L)
{
	OPT();
	const uint8_t *data = tox_options_get_savedata_data(opt);
	pushc(L, (const char *)data, tox_options_get_savedata_length(opt));
	return 1;
}

int set_savedata_data(lua_State *L)
{
	OPT();
	size_t len;
	const char *data = luaL_checklstring(L, 2, &len);
	pushb(L, tox_options_set_savedata_data(opt, (const uint8_t *)data, len));
	return 1;
};

typedef struct {
	lua_State *L;
	int log_ref;
} lOptCb;
void log_cb(Tox *tox, Tox_Log_Level level, const char *file, uint32_t line, const char *func, const char *message, void *user_data)
{
	tox = NULL;
	lOptCb *ref = (lOptCb *)user_data;
	if (!ref->log_ref) return;
	lua_State *L = ref->L;
	lua_rawgeti(L, LUA_REGISTRYINDEX, ref->log_ref);

	pushi(L, level);
	pushs(L, file);
	pushi(L, line);
	pushs(L, func);
	pushs(L, message);

	if (lua_pcall(L, 5, 0, 0) != LUA_OK) {
		fprintf(stderr, "lua error: %s\n",
			lua_tostring(L, -1));
		lua_pop(L, 1);
	}
}
int set_log_callback(lua_State* L)
{
	void **ud = luaL_checkudata(L, 1, "Tox_Options");

	luaL_checktype(L, 2, LUA_TFUNCTION);
	lua_pushvalue(L, 2);

	((lOptCb *)ud[1])->log_ref = luaL_ref(L, LUA_REGISTRYINDEX);

	tox_options_set_log_callback((Tox_Options *)*ud, log_cb);

	return 0;
}

// TODO: experimental opts

// TODO: default
// TODO: copy

ENUMSTR(err_options_new);
int options(lua_State* L)
{
	void **ud = lua_newuserdata(L, sizeof(void *) * 2);
	luaL_setmetatable(L, "Tox_Options");

	Tox_Err_Options_New err;
	*ud = tox_options_new(&err);
	pushi(L, (int)err);
	lua_insert(L, -2);

	if (err == TOX_ERR_OPTIONS_NEW_OK)
	{
		lOptCb *loptcb = malloc(sizeof(loptcb));

		loptcb->L = L;

		tox_options_set_log_callback(*ud, log_cb);
		tox_options_set_log_user_data(*ud, loptcb);

		ud[1] = loptcb;
	}

	return 2;
}

// TODO: free (GC)

static LuaMethod opt_fields[] = {
	A(get_savedata_type)
	A(set_savedata_type)
	A(set_savedata_data)
	A(set_log_callback)
	{ NULL, NULL }
};

void main_tox_options(lua_State *L)
{
	luaL_newmetatable(L, "Tox_Options");
	INDEX(opt);
	lua_pop(L, 1);

	ENUM(PROXY_TYPE_NONE);
	ENUM(PROXY_TYPE_HTTP);
	ENUM(PROXY_TYPE_SOCKS5);
	ENUMSF(proxy_type);

	ENUM(SAVEDATA_TYPE_NONE);
	ENUM(SAVEDATA_TYPE_TOX_SAVE);
	ENUM(SAVEDATA_TYPE_SECRET_KEY);
	ENUMSF(savedata_type);

	ENUM(ERR_OPTIONS_NEW_OK);
	ENUM(ERR_OPTIONS_NEW_MALLOC);
	ENUMSF(err_options_new);

	FUNC(options);
}

#undef OPT
