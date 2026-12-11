#include "tox_log_level.h"

#include "helper.h"

#include <tox/tox_log_level.h>

ENUMSTR(log_level);

void main_tox_log_level(lua_State *L)
{
	ENUM(LOG_LEVEL_TRACE);
	ENUM(LOG_LEVEL_DEBUG);
	ENUM(LOG_LEVEL_INFO);
	ENUM(LOG_LEVEL_WARNING);
	ENUM(LOG_LEVEL_ERROR);
	ENUMSF(log_level);
}
