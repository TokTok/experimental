#pragma once

#include <lauxlib.h>
#include <lua.h>
#include <stdbool.h>
#include <string.h>

void pushn(lua_State* L);
void pushi(lua_State* L, int v);
void pushd(lua_State* L, double v);
void pushb(lua_State* L, bool v);
void pushs(lua_State* L, const char* v);
void pushc(lua_State* L, const char* v, size_t l);
void pushf(lua_State* L, lua_CFunction fn);
void field(lua_State* L, const char* name);

#define _STR(x) #x
#define STR(x) _STR(X)
#define _CAT(a, b) a##b
#define CAT(a, b) _CAT(a, b)

// X for exception
#define X(...) luaL_error(L, __VA_ARGS__)
// X, Type
#define XT(c, e) X("Invalid type for %s argument, expected %s", c, e);
// X, Count
#define XC X("Amount of arguments (%d) are not valid", lua_gettop(L) - 1);
// X, Count. Custom count
#define XCC(c) X("Amount of arguments (%d) are not valid", c);
// FUNCtion
#define FUNC(name) \
  pushf(L, name);  \
  field(L, #name);
// ENUM
#define ENUM(name)      \
  pushi(L, TOX_##name); \
  field(L, STR(name));
// ENUM to STRing
#define ENUMSTR(fn)                                                    \
  int l_##fn(lua_State* L) {                                           \
    pushs(L, CAT(tox_, CAT(fn, _to_string))(luaL_checkinteger(L, 1))); \
    return 1;                                                          \
  }
// ENUM to String Function pushing
#define ENUMSF(fn)  \
  pushf(L, l_##fn); \
  field(L, STR(CAT(fn, _to_string)));

typedef int (*LuaMethodFn)(lua_State*);
typedef struct {
  const char* name;
  LuaMethodFn fn;
} LuaMethod;
int generic_index(lua_State* L);

#define A(fname) {#fname, fname},
#define INDEX(cls)                                    \
  lua_pushlightuserdata(L, (void*)CAT(cls, _fields)); \
  lua_pushcclosure(L, generic_index, 1);              \
  lua_setfield(L, -2, "__index");
