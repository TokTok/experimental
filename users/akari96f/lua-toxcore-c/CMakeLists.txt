cmake_minimum_required(VERSION 3.15...3.31) # Untested on newer
project(lua-toxcore-c VERSION 0.2.23.1
	DESCRIPTION "Lua binding for TokTok’s c-toxcore"
	LANGUAGES C
)

# https://github.com/Tangent128/luasdl2/blob/master/CMakeLists.txt
set(WITH_LUAVER "5.5"
	CACHE STRING "Version of Lua to use: 5.5 (default), 5.4, 5.3, 5.2, 5.1 or JIT)")

add_library(lua_toxcore_c SHARED
	src/main.c
	src/helper.c
	src/tox.c
	src/tox_options.c
	src/tox_log_level.c
)

add_compile_definitions(
		TOX_HIDE_DEPRECATED
)

find_package(PkgConfig REQUIRED)
pkg_check_modules(TOXCORE REQUIRED toxcore)
if (WITH_LUAVER MATCHES "JIT")
	pkg_check_modules(LUA REQUIRED luajit)
else ()
	pkg_check_modules(LUA REQUIRED lua${WITH_LUAVER})
endif ()

include_directories(${TOXCORE_INCLUDE_DIRS})
include_directories(${LUAJIT_INCLUDE_DIRS})

target_include_directories(lua_toxcore_c PRIVATE
	${TOXCORE_INCLUDE_DIRS}
	${LUA_INCLUDE_DIRS}
)
target_link_libraries(lua_toxcore_c
	${TOXCORE_LINK_LIBRARIES}
	${LUA_LINK_LIBRARIES}
)
