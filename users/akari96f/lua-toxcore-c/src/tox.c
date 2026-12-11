#include "tox.h"

#include "helper.h"

#include <lualib.h>
#include <lauxlib.h>
#include <stdlib.h>

#define VRS(v) \
	int version_##v(lua_State *L) \
	{ \
		pushi(L, (int)tox_version_##v()); \
		return 1; \
	}
VRS(major);
VRS(minor);
VRS(patch);
#undef VRS

#define NRF(name) (*ud)->name = LUA_NOREF;
#define NOREF_LTOX() \
NRF(self_connection_status)

int version_is_compatible(lua_State *L)
{
	int major = luaL_checkinteger(L, 1);
	int minor = luaL_checkinteger(L, 2);
	int patch = luaL_checkinteger(L, 3);

	pushb(L, tox_version_is_compatible(major, minor, patch));

	return 1;
}

#define SIZEB(name) \
	int name(lua_State *L) \
	{ \
		pushi(L, (int)tox_##name()); \
		return 1; \
	}

#define SIZE(name) SIZEB(name##_size)

SIZE(public_key);
SIZE(secret_key);
SIZE(dht_id);
SIZE(conference_id);
SIZE(nospam);
SIZE(address);

#define LENGTH(name) SIZEB(name##_length)
#define LENGTHM(name) LENGTH(max_##name)

LENGTHM(name);
LENGTHM(status_message);
LENGTHM(friend_request);
LENGTHM(message);
SIZEB(max_custom_packet_size);
LENGTH(hash);
LENGTH(file_id);
LENGTHM(filename);
LENGTHM(hostname);

ENUMSTR(user_status);
ENUMSTR(message_type);

// ifdef luajit
#if 0
extern void lua_insert(lua_State *L, int idx, int n);
#else
extern void lua_rotate(lua_State *L, int idx, int n);
#endif

ENUMSTR(err_new);
int tox(lua_State *L)
{
	Tox_Options *opt = *((Tox_Options **)luaL_checkudata(L, 1, "Tox_Options"));

	lTox **ud = (lTox **)lua_newuserdata(L, sizeof(lTox *));
	luaL_setmetatable(L, "Tox");
	*ud = calloc(1, sizeof(lTox));
	lua_pushvalue(L, -1);
	(*ud)->selfRef = luaL_ref(L, LUA_REGISTRYINDEX);

	Tox_Err_New err;
	(*ud)->tox = tox_new(opt, &err);
	pushi(L, (int)err);
	lua_insert(L, -2);

	(*ud)->L = L;
	(*ud)->luaData = LUA_NOREF;
	NOREF_LTOX();

	return 2;
}

#define TOX() \
	lTox *ltox = *(lTox **)luaL_checkudata(L, 1, "Tox"); \
	Tox *tox = ltox->tox;
// CallBack
#define CB(name, pushers, c, ...) \
	void name##_cb(Tox *tox, __VA_ARGS__, void *user_data) \
	{ \
		tox = NULL; /* shutup compiler */ \
		lTox *ltox = (lTox *)user_data; \
		lua_State *L = ltox->L; \
		lua_rawgeti(L, LUA_REGISTRYINDEX, ltox->name); \
		if (ltox->selfRef == LUA_NOREF) \
			pushn(L); \
		else \
			lua_rawgeti(L, LUA_REGISTRYINDEX, ltox->selfRef); \
		pushers \
		if (ltox->luaData == LUA_NOREF) \
			pushn(L); \
		else \
			lua_rawgeti(L, LUA_REGISTRYINDEX, ltox->luaData); \
		if (lua_pcall(L, c+2, 0, 0) != LUA_OK) { \
			fprintf(stderr, "lua callback error: %s\n", lua_tostring(L, -1)); \
			lua_pop(L, 1); \
		} \
	} \
	int callback_##name(lua_State *L) \
	{ \
		TOX(); \
		luaL_checktype(L, 2, LUA_TFUNCTION); \
		if (ltox->name != LUA_NOREF)  \
			luaL_unref(L, LUA_REGISTRYINDEX, ltox->name); \
		lua_pushvalue(L, 2); \
		ltox->name = luaL_ref(L, LUA_REGISTRYINDEX); \
		tox_callback_##name(tox, name##_cb); \
		return 0; \
	}

int get_savedata_size(lua_State *L)
{
	TOX();
	pushi(L, (int)tox_get_savedata_size(tox));
	return 1;
}

int get_savedata(lua_State *L)
{
	TOX();
	size_t size = tox_get_savedata_size(tox);
	uint8_t *car = (uint8_t *)malloc(size);
	tox_get_savedata(tox, car);
	pushc(L, (const char *)car, size);
	free(car);
	return 1;
}

#define GETBSARGS() \
	TOX();\
	size_t host_len; \
	const char *host = luaL_checklstring(L, 2, &host_len); \
	uint16_t port = (uint16_t)luaL_checkinteger(L, 3); \
	size_t pk_len; \
	const char *pk = luaL_checklstring(L, 4, &pk_len); \
	if (pk_len != tox_public_key_size()) \
		return luaL_error(L, "public key must be %d bytes", tox_public_key_size()); \
	Tox_Err_Bootstrap err; \

ENUMSTR(err_bootstrap);
int bootstrap(lua_State *L)
{
	GETBSARGS();
	pushb(L, tox_bootstrap(tox, host, port, (const uint8_t*)pk, &err));
	pushi(L, err);
	return 2;
}
int add_tcp_relay(lua_State *L)
{
	GETBSARGS();
	pushb(L, tox_add_tcp_relay(tox, host, port, (const uint8_t*)pk, &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(connection);
int self_get_connection_status(lua_State *L)
{
	TOX();
	pushi(L, tox_self_get_connection_status(tox));
	return 1;
}
CB(self_connection_status,
	pushi(L, connection_status);
	, 1, Tox_Connection connection_status);

int iteration_interval(lua_State *L)
{
	TOX();
	pushi(L, (int)tox_iteration_interval(tox));
	return 1;
}
int iterate(lua_State *L)
{
	TOX();
	if (!lua_isnoneornil(L, 2))
	{
		if (ltox->luaData != LUA_NOREF)
			luaL_unref(L, LUA_REGISTRYINDEX, ltox->luaData);
		lua_pushvalue(L, 2);
		ltox->luaData = luaL_ref(L, LUA_REGISTRYINDEX);
	}
	else
	{
		luaL_unref(L, LUA_REGISTRYINDEX, ltox->luaData);
		ltox->luaData = LUA_NOREF;
	}
	tox_iterate(tox, ltox);
	return 0;
}

int self_get_address(lua_State *L)
{
	TOX();
	size_t size = tox_address_size();
	uint8_t car[size];
	tox_self_get_address(tox, car);
	pushc(L, (char *)car, size);
	return 1;
}

int self_set_nospam(lua_State *L)
{
	TOX();
	tox_self_set_nospam(tox, luaL_checkinteger(L, 2));
	return 0;
}

int self_get_nospam(lua_State *L)
{
	TOX();
	pushi(L, tox_self_get_nospam(tox));
	return 1;
}

int self_get_public_key(lua_State *L)
{
	TOX();
	size_t size = tox_public_key_size();
	uint8_t car[size];
	tox_self_get_public_key(tox, car);
	pushc(L, (char *)car, size);
	return 1;
}

int self_get_secret_key(lua_State *L)
{
	TOX();
	size_t size = tox_secret_key_size();
	uint8_t car[size];
	tox_self_get_secret_key(tox, car);
	pushc(L, (char *)car, size);
	return 1;
}

ENUMSTR(err_set_info);

int self_set_name(lua_State *L)
{
	TOX();
	size_t len;
	const char *name = luaL_checklstring(L, 2, &len);
	Tox_Err_Set_Info err;
	pushb(L, tox_self_set_name(tox, (const uint8_t *)name, len, &err));
	pushi(L, err);
	return 2;
}

int self_get_name(lua_State *L)
{
	TOX();
	size_t len = tox_self_get_name_size(tox);
	uint8_t buf[len];
	tox_self_get_name(tox, buf);
	pushc(L, (const char *)buf, len);
	return 1;
}

int self_set_status_message(lua_State *L)
{
	TOX();
	size_t len;
	const char *status_message = luaL_checklstring(L, 2, &len);
	Tox_Err_Set_Info err;
	pushb(L, tox_self_set_status_message(tox, (const uint8_t *)status_message, len, &err));
	pushi(L, err);
	return 2;
}

int self_get_status_message(lua_State *L)
{
	TOX();
	size_t len = tox_self_get_status_message_size(tox);
	uint8_t buf[len];
	tox_self_get_status_message(tox, buf);
	pushc(L, (const char *)buf, len);
	return 1;
}

int self_set_status(lua_State *L)
{
	TOX();
	tox_self_set_status(tox, (Tox_User_Status)luaL_checkinteger(L, 2));
	return 0;
}
int self_get_status(lua_State *L)
{
	TOX();
	pushi(L, tox_self_get_status(tox));
	return 1;
}

ENUMSTR(err_friend_add);
int friend_add(lua_State *L)
{
	TOX();
	size_t addr_len;
	const char *addr = luaL_checklstring(L, 2, &addr_len);
	if (addr_len != tox_address_size())
		return luaL_error(L, "address must be %d bytes");
	size_t msg_len;
	const char *msg = luaL_checklstring(L, 3, &msg_len);
	Tox_Err_Friend_Add err;
	Tox_Friend_Number fid = tox_friend_add(tox, (uint8_t *)addr, (uint8_t *)msg, msg_len, &err);
	pushi(L, err);
	pushi(L, fid);
	return 2;
}
int friend_add_norequest(lua_State *L)
{
	TOX();
	size_t pk_len;
	const char *pk = luaL_checklstring(L, 2, &pk_len);
	if (pk_len != tox_public_key_size())
		return luaL_error(L, "public key must be %d bytes");
	Tox_Err_Friend_Add err;
	Tox_Friend_Number fid = tox_friend_add_norequest(tox, (uint8_t *)pk, &err);
	pushi(L, err);
	pushi(L, fid);
	return 2;
}

ENUMSTR(err_friend_delete);
int friend_delete(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Delete err;
	pushb(L, tox_friend_delete(tox, luaL_checkinteger(L, 2), &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(err_friend_by_public_key);
int friend_by_public_key(lua_State *L)
{
	TOX();
	size_t pk_len;
	const char *pk = luaL_checklstring(L, 2, &pk_len);
	if (pk_len != tox_public_key_size())
		return luaL_error(L, "public key must be %d bytes");
	Tox_Err_Friend_By_Public_Key err;
	Tox_Friend_Number fid = tox_friend_by_public_key(tox, (uint8_t *)pk, &err);
	pushi(L, err);
	pushi(L, fid);
	return 2;
}

int friend_exists(lua_State *L)
{
	TOX();
	pushb(L, tox_friend_exists(tox, luaL_checkinteger(L, 2)));
	return 1;
}

int self_get_friend_list(lua_State *L)
{
	TOX();
	size_t count = tox_self_get_friend_list_size(tox);
	Tox_Friend_Number list[count];
	tox_self_get_friend_list(tox, list);
	lua_createtable(L, (int)count, 0);
	for (size_t i = 0; i < count; i++) {
		pushi(L, list[i]);
		lua_rawseti(L, -2, (lua_Integer)i + 1);
	}
	return 1;
}

ENUMSTR(err_friend_get_public_key);
int friend_get_public_key(lua_State *L)
{
	TOX();
	size_t size = tox_public_key_size();
	uint8_t pkey[size];
	Tox_Err_Friend_Get_Public_Key err;
	pushb(L, tox_friend_get_public_key(tox, luaL_checkinteger(L, 2), pkey, &err));
	pushi(L, err);
	pushc(L, (char *)pkey, size);
	return 3;
}

ENUMSTR(err_friend_get_last_online);
int friend_get_last_online(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Get_Last_Online err;
	uint64_t lon = tox_friend_get_last_online(tox, luaL_checkinteger(L, 2), &err);
	pushi(L, err);
	pushi(L, lon);
	return 2;
}

ENUMSTR(err_friend_query);

int friend_get_name(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Query err;
	size_t len = tox_friend_get_name_size(tox, luaL_checkinteger(L, 2), &err);
	if (err != TOX_ERR_FRIEND_QUERY_OK) {
		pushb(L, false);
		pushi(L, err);
		return 2;
	}
	uint8_t buf[len];
	pushb(L, tox_friend_get_name(tox, luaL_checkinteger(L, 2), buf, &err));
	pushi(L, err);
	pushc(L, (const char *)buf, len);
	return 3;
}
CB(friend_name,
	pushi(L, fid);
	pushc(L, (const char *)name, length);
	, 2, Tox_Friend_Number fid, const uint8_t *name, size_t length);

int friend_get_status_message(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Query err;
	size_t len = tox_friend_get_status_message_size(tox, luaL_checkinteger(L, 2), &err);
	if (err != TOX_ERR_FRIEND_QUERY_OK) {
		pushb(L, false);
		pushi(L, err);
		return 2;
	}
	uint8_t buf[len];
	pushb(L, tox_friend_get_status_message(tox, luaL_checkinteger(L, 2), buf, &err));
	pushi(L, err);
	pushc(L, (const char *)buf, len);
	return 3;
}
CB(friend_status_message,
	pushi(L, fid);
	pushc(L, (const char *)status_message, length);
	, 2, Tox_Friend_Number fid, const uint8_t *status_message, size_t length);

int friend_get_status(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Query err;
	Tox_User_Status stat = tox_friend_get_status(tox, luaL_checkinteger(L, 2), &err);
	pushi(L, err);
	pushi(L, stat);
	return 2;
}
CB(friend_status,
	pushi(L, fid);
	pushi(L, (int)status);
	, 2, Tox_Friend_Number fid, Tox_User_Status status);

int friend_get_connection_status(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Query err;
	Tox_Connection stat = tox_friend_get_connection_status(tox, luaL_checkinteger(L, 2), &err);
	pushi(L, err);
	pushi(L, stat);
	return 2;
}
CB(friend_connection_status,
	pushi(L, fid);
	pushi(L, (int)status);
	, 2, Tox_Friend_Number fid, Tox_Connection status);

int friend_get_typing(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Query err;
	bool stat = tox_friend_get_typing(tox, luaL_checkinteger(L, 2), &err);
	pushi(L, err);
	pushi(L, stat);
	return 2;
}
CB(friend_typing,
	pushi(L, fid);
	pushb(L, typing);
	, 2, Tox_Friend_Number fid, bool typing);

ENUMSTR(err_set_typing);
int self_set_typing(lua_State *L)
{
	TOX();
	Tox_Err_Set_Typing err;
	pushb(L, tox_self_set_typing(tox, luaL_checkinteger(L, 2), lua_toboolean(L, 3), &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(err_friend_send_message);
int friend_send_message(lua_State *L)
{
	TOX();
	size_t msg_len;
	const char *msg = luaL_checklstring(L, 4, &msg_len);
	Tox_Err_Friend_Send_Message err;
	Tox_Friend_Message_Id mid = tox_friend_send_message(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), (uint8_t *)msg, msg_len, &err);
	pushi(L, err);
	pushi(L, mid);
	return 2;
}
CB(friend_read_receipt,
	pushi(L, fid);
	pushi(L, mid);
	, 2, Tox_Friend_Number fid, Tox_Friend_Message_Id mid);
CB(friend_request,
	pushc(L, (const char *)pkey, tox_public_key_size());
	pushc(L, (const char *)message, length);
	, 2, const uint8_t *pkey, const uint8_t *message, size_t length);
CB(friend_message,
	pushi(L, fid);
	pushi(L, type);
	pushc(L, (const char *)message, length);
	, 3, Tox_Friend_Number fid, Tox_Message_Type type, const uint8_t *message, size_t length);

int hash(lua_State *L)
{
	size_t len;
	const char *data = luaL_checklstring(L, 1, &len);
	size_t size = tox_hash_length();
	uint8_t hash[size];
	if (!tox_hash(hash, (const uint8_t *)data, len))
		pushn(L);
	else
		pushc(L, (char *)hash, size);
	return 1;
}

ENUMSTR(file_control);
ENUMSTR(err_file_control);

int file_control(lua_State *L)
{
	TOX();
	Tox_Err_File_Control err;
	pushb(L, tox_file_control(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), luaL_checkinteger(L, 4), &err));
	pushi(L, err);
	return 2;
}
CB(file_recv_control,
	pushi(L, fid);
	pushi(L, fiid);
	pushi(L, control);
	, 3, Tox_Friend_Number fid, Tox_File_Number fiid, Tox_File_Control control);

ENUMSTR(err_file_seek);
int file_seek(lua_State *L)
{
	TOX();
	Tox_Err_File_Seek err;
	pushb(L, tox_file_seek(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), luaL_checkinteger(L, 4), &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(err_file_get);
int file_get_file_id(lua_State *L)
{
	TOX();
	Tox_Err_File_Get err;
	size_t size = tox_file_id_length();
	uint8_t id[size];
	pushb(L, tox_file_get_file_id(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), id, &err));
	pushi(L, err);
	pushc(L, (char *)id, size);
	return 3;
}

ENUMSTR(err_file_by_id);
int file_by_id(lua_State *L)
{
	TOX();
	Tox_Err_File_By_Id err;
	uint8_t *id = (uint8_t *)luaL_checkstring(L, 3);
	Tox_File_Number fiid = tox_file_by_id(tox, luaL_checkinteger(L, 2), id, &err);
	pushi(L, err);
	pushi(L, fiid);
	return 2;
}

ENUMSTR(err_file_send);
int file_send(lua_State *L)
{
	TOX();
	Tox_Err_File_Send err;
	uint8_t *id = (uint8_t *)luaL_checkstring(L, 5);
	size_t name_len;
	uint8_t *name = (uint8_t *)luaL_checklstring(L, 6, &name_len);
	Tox_File_Number fid = tox_file_send(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), luaL_checkinteger(L, 4), id, name, name_len, &err);
	pushi(L, err);
	pushi(L, fid);
	return 2;
}

ENUMSTR(err_file_send_chunk);
int file_send_chunk(lua_State *L)
{
	TOX();
	size_t data_len;
	const char *data = luaL_checklstring(L, 5, &data_len);
	Tox_Err_File_Send_Chunk err;
	pushb(L, tox_file_send_chunk(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), luaL_checkinteger(L, 4), (const uint8_t *)data, data_len, &err));
	pushi(L, err);
	return 2;
}

CB(file_chunk_request,
	pushi(L, fid);
	pushi(L, fiid);
	pushi(L, position);
	pushi(L, length);
	, 4, Tox_Friend_Number fid, Tox_File_Number fiid, uint64_t position, size_t length);

CB(file_recv,
	pushi(L, fid);
	pushi(L, fiid);
	pushi(L, kind);
	pushi(L, file_size);
	pushc(L, (const char *)filename, filename_length);
	, 5, Tox_Friend_Number fid, Tox_File_Number fiid, uint32_t kind, uint64_t file_size, const uint8_t *filename, size_t filename_length);

CB(file_recv_chunk,
	pushi(L, fid);
	pushi(L, fiid);
	pushi(L, position);
	pushc(L, (const char *)data, length);
	, 4, Tox_Friend_Number fid, Tox_File_Number fiid, uint64_t position, const uint8_t *data, size_t length);

CB(conference_invite,
	pushi(L, fid);
	pushi(L, type);
	pushc(L, (const char *)cookie, length);
	, 3, Tox_Friend_Number fid, Tox_Conference_Type type, const uint8_t cookie[], size_t length);

CB(conference_connected,
	pushi(L, cid);
	, 1, Tox_Conference_Number cid);

CB(conference_message,
	pushi(L, cid);
	pushi(L, pid);
	pushi(L, type);
	pushc(L, (const char *)message, length);
	, 4, Tox_Conference_Number cid, Tox_Conference_Peer_Number pid, Tox_Message_Type type, const uint8_t message[], size_t length);

CB(conference_title,
	pushi(L, cid);
	pushi(L, pid);
	pushc(L, (const char *)title, length);
	, 3, Tox_Conference_Number cid, Tox_Conference_Peer_Number pid, const uint8_t title[], size_t length);


CB(conference_peer_name,
	pushi(L, cid);
	pushi(L, pid);
	pushc(L, (const char *)name, length);
	, 3, Tox_Conference_Number cid, Tox_Conference_Peer_Number pid, const uint8_t name[], size_t length);

CB(conference_peer_list_changed,
	pushi(L, cid);
	, 1, Tox_Conference_Number cid);

ENUMSTR(err_conference_new);
int conference_new(lua_State *L)
{
	TOX();
	Tox_Err_Conference_New err;
	Tox_Conference_Number c = tox_conference_new(tox, &err);
	pushi(L, err);
	pushi(L, c);
	return 2;
}

ENUMSTR(err_conference_delete);
int conference_delete(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Delete err;
	pushb(L, tox_conference_delete(tox, luaL_checkinteger(L, 2), &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(err_conference_peer_query);
int conference_peer_count(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Peer_Query err;
	uint32_t c = tox_conference_peer_count(tox, luaL_checkinteger(L, 2), &err);
	pushi(L, err);
	pushi(L, c);
	return 2;
}
int conference_peer_get_name(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Peer_Query err;
	size_t len = tox_conference_peer_get_name_size(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), &err);
	if (err != TOX_ERR_FRIEND_QUERY_OK) {
		pushb(L, false);
		pushi(L, err);
		return 2;
	}
	uint8_t buf[len];
	pushb(L, tox_conference_peer_get_name(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), buf, &err));
	pushi(L, err);
	pushc(L, (const char *)buf, len);
	return 3;
}
int conference_peer_get_public_key(lua_State *L)
{
	TOX();
	size_t size = tox_public_key_size();
	uint8_t pkey[size];
	Tox_Err_Conference_Peer_Query err;
	pushb(L, tox_conference_peer_get_public_key(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), pkey, &err));
	pushi(L, err);
	pushc(L, (char *)pkey, size);
	return 3;
}
int conference_peer_number_is_ours(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Peer_Query err;
	pushb(L, tox_conference_peer_number_is_ours(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), &err));
	pushi(L, err);
	return 2;
}
int conference_offline_peer_count(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Peer_Query err;
	uint32_t c = tox_conference_offline_peer_count(tox, luaL_checkinteger(L, 2), &err);
	pushi(L, err);
	pushi(L, c);
	return 2;
}
int conference_offline_peer_get_name(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Peer_Query err;
	size_t len = tox_conference_offline_peer_get_name_size(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), &err);
	if (err != TOX_ERR_FRIEND_QUERY_OK) {
		pushb(L, false);
		pushi(L, err);
		return 2;
	}
	uint8_t buf[len];
	pushb(L, tox_conference_offline_peer_get_name(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), buf, &err));
	pushi(L, err);
	pushc(L, (const char *)buf, len);
	return 3;
}
int conference_offline_peer_get_public_key(lua_State *L)
{
	TOX();
	size_t size = tox_public_key_size();
	uint8_t pkey[size];
	Tox_Err_Conference_Peer_Query err;
	pushb(L, tox_conference_offline_peer_get_public_key(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), pkey, &err));
	pushi(L, err);
	pushc(L, (char *)pkey, tox_public_key_size());
	return 3;
}
int conference_offline_peer_get_last_active(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Peer_Query err;
	uint64_t t = tox_conference_offline_peer_get_last_active(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), &err);
	pushi(L, err);
	pushi(L, t);
	return 2;
}

ENUMSTR(err_conference_set_max_offline);
int conference_set_max_offline(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Set_Max_Offline err;
	pushb(L, tox_conference_set_max_offline(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(err_conference_invite);
int conference_invite(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Invite err;
	pushb(L, tox_conference_invite(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(err_conference_join);
int conference_join(lua_State *L)
{
	TOX();
	size_t len;
	const char *cookie = luaL_checklstring(L, 2, &len);
	Tox_Err_Conference_Join err;
	Tox_Conference_Number c = tox_conference_join(tox, luaL_checkinteger(L, 2), (const uint8_t *)cookie, len, &err);
	pushi(L, err);
	pushi(L, c);
	return 2;
}

ENUMSTR(err_conference_send_message);
int conference_send_message(lua_State *L)
{
	TOX();
	size_t len;
	const char *msg = luaL_checklstring(L, 2, &len);
	Tox_Err_Conference_Send_Message err;
	pushb(L, tox_conference_send_message(tox, luaL_checkinteger(L, 2), luaL_checkinteger(L, 3), (const uint8_t *)msg, len, &err));
	pushi(L, err);
	return 2;
}

ENUMSTR(err_conference_title);
int conference_get_title(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Title err;
	size_t len = tox_conference_get_title_size(tox, luaL_checkinteger(L, 2), &err);
	if (err != TOX_ERR_CONFERENCE_TITLE_OK) {
		pushb(L, false);
		pushi(L, err);
		return 2;
	}
	uint8_t buf[len];
	pushb(L, tox_conference_get_title(tox, luaL_checkinteger(L, 2), buf, &err));
	pushi(L, err);
	pushc(L, (const char *)buf, len);
	return 3;
}
int conference_set_title(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Title err;
	size_t len;
	const char *name = luaL_checklstring(L, 3, &len);
	pushb(L, tox_conference_set_title(tox, luaL_checkinteger(L, 2), (const uint8_t *)name, len, &err));
	return 2;
}

int conference_get_chatlist(lua_State *L)
{
	TOX();
	size_t count = tox_conference_get_chatlist_size(tox);
	Tox_Conference_Number list[count];
	tox_conference_get_chatlist(tox, list);
	lua_createtable(L, (int)count, 0);
	for (size_t i = 0; i < count; i++) {
		pushi(L, list[i]);
		lua_rawseti(L, -2, (lua_Integer)i + 1);
	}
	return 1;
}

int conference_get_type(lua_State *L)
{
	TOX();
	Tox_Err_Conference_Get_Type err;
	Tox_Conference_Type type = tox_conference_get_type(tox, luaL_checkinteger(L, 2), &err);
	pushi(L, err);
	pushi(L, type);
	return 2;
}

int conference_by_number(lua_State *L)
{
	TOX();
	Tox_Err_Conference_By_Id err;
	Tox_Conference_Number cid = tox_conference_by_id(tox, (const uint8_t *)luaL_checkstring(L, 2), &err);
	pushi(L, err);
	pushi(L, cid);
	return 2;
}

ENUMSTR(err_friend_custom_packet);
int friend_send_lossy_packet(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Custom_Packet err;
	size_t size;
	pushb(L, tox_friend_send_lossy_packet(tox, luaL_checkinteger(L, 2), (const uint8_t *)luaL_checklstring(L, 3, &size), size, &err));
	pushi(L, err);
	return 2;
}
int friend_send_lossless_packet(lua_State *L)
{
	TOX();
	Tox_Err_Friend_Custom_Packet err;
	size_t size;
	pushb(L, tox_friend_send_lossless_packet(tox, luaL_checkinteger(L, 2), (const uint8_t *)luaL_checklstring(L, 3, &size), size, &err));
	pushi(L, err);
	return 2;
}

CB(friend_lossy_packet,
	pushi(L, friend_number);
	pushc(L, (const char *)data, length);
	, 2, Tox_Friend_Number friend_number, const uint8_t data[], size_t length);
CB(friend_lossless_packet,
	pushi(L, friend_number);
	pushc(L, (const char *)data, length);
	, 2, Tox_Friend_Number friend_number, const uint8_t data[], size_t length);

int self_get_dht_id(lua_State *L)
{
	TOX();
	Tox_Dht_Id id;
	tox_self_get_dht_id(tox, (uint8_t *)&id);
	pushc(L, (const char *)id, tox_dht_id_size());
	return 1;
}
ENUMSTR(err_get_port);
int self_get_udp_port(lua_State *L)
{
	TOX();
	Tox_Err_Get_Port err;
	uint16_t port = tox_self_get_udp_port(tox, &err);
	pushi(L, err);
	pushi(L, port);
	return 2;
}
int self_get_tcp_port(lua_State *L)
{
	TOX();
	Tox_Err_Get_Port err;
	uint16_t port = tox_self_get_tcp_port(tox, &err);
	pushi(L, err);
	pushi(L, port);
	return 2;
}

#undef LENGTHM
#undef LENGTH
#undef SIZE
#undef SIZEB
#undef GETBSARGS
#undef NRF
#undef NOREF_LTOX
#undef TOX
#undef CB

static LuaMethod tox_fields[] = {
	A(get_savedata_size)
	A(get_savedata)

	A(bootstrap)
	A(add_tcp_relay)

	A(self_get_connection_status)
	A(callback_self_connection_status)

	A(iteration_interval)
	A(iterate)

	A(self_get_address)
	A(self_set_nospam)
	A(self_get_nospam)
	A(self_get_public_key)
	A(self_get_secret_key)

	A(self_set_name)
	A(self_get_name)
	A(self_get_status_message)
	A(self_set_status_message)
	A(self_set_status)
	A(self_get_status)

	A(friend_add)
	A(friend_add_norequest)
	A(friend_delete)
	A(friend_by_public_key)
	A(friend_exists)
	A(self_get_friend_list)
	A(friend_get_public_key)
	A(friend_get_last_online)
	A(friend_get_name)
	A(callback_friend_name)
	A(friend_get_status_message)
	A(callback_friend_status_message)
	A(friend_get_status)
	A(callback_friend_status)
	A(friend_get_connection_status)
	A(callback_friend_connection_status)
	A(friend_get_typing)
	A(callback_friend_typing)
	A(self_set_typing)
	A(friend_send_message)
	A(callback_friend_read_receipt)
	A(callback_friend_request)
	A(callback_friend_message)

	A(file_control)
	A(callback_file_recv_control)
	A(file_seek)
	A(file_get_file_id)
	A(file_by_id)
	A(file_send)
	A(file_send_chunk)
	A(callback_file_chunk_request)
	A(callback_file_recv)
	A(callback_file_recv_chunk)

	A(callback_conference_invite)
	A(callback_conference_connected)
	A(callback_conference_message)
	A(callback_conference_title)
	A(callback_conference_peer_name)
	A(callback_conference_peer_list_changed)

	{ NULL, NULL }
};

void main_tox(lua_State *L)
{
	luaL_newmetatable(L, "Tox");
	INDEX(tox);
	lua_pop(L, 1);

	FUNC(version_major);
	FUNC(version_minor);
	FUNC(version_patch);
	FUNC(version_is_compatible);

	FUNC(public_key_size);
	FUNC(secret_key_size);
	FUNC(dht_id_size);
	FUNC(conference_id_size);
	FUNC(nospam_size);
	FUNC(address_size);
	FUNC(max_name_length);
	FUNC(max_status_message_length);
	FUNC(max_friend_request_length);
	FUNC(max_message_length);
	FUNC(max_custom_packet_size);
	FUNC(hash_length);
	FUNC(file_id_length);
	FUNC(max_filename_length);
	FUNC(max_hostname_length);

	ENUM(USER_STATUS_NONE);
	ENUM(USER_STATUS_AWAY);
	ENUM(USER_STATUS_BUSY);
	ENUMSF(user_status);

	ENUM(MESSAGE_TYPE_NORMAL);
	ENUM(MESSAGE_TYPE_ACTION);
	ENUMSF(message_type);

	ENUM(ERR_NEW_OK);
	ENUM(ERR_NEW_NULL);
	ENUM(ERR_NEW_MALLOC);
	ENUM(ERR_NEW_PORT_ALLOC);
	ENUM(ERR_NEW_PROXY_BAD_TYPE);
	ENUM(ERR_NEW_PROXY_BAD_HOST);
	ENUM(ERR_NEW_PROXY_BAD_PORT);
	ENUM(ERR_NEW_PROXY_NOT_FOUND);
	ENUM(ERR_NEW_LOAD_ENCRYPTED);
	ENUM(ERR_NEW_LOAD_BAD_FORMAT);
	ENUMSF(err_new);

	FUNC(tox);

	ENUM(ERR_BOOTSTRAP_OK);
	ENUM(ERR_BOOTSTRAP_NULL);
	ENUM(ERR_BOOTSTRAP_BAD_HOST);
	ENUM(ERR_BOOTSTRAP_BAD_PORT);
	ENUMSF(err_bootstrap);

	ENUM(CONNECTION_NONE);
	ENUM(CONNECTION_TCP);
	ENUM(CONNECTION_UDP)
	ENUMSF(connection);

	ENUM(ERR_SET_INFO_OK);
	ENUM(ERR_SET_INFO_NULL);
	ENUM(ERR_SET_INFO_TOO_LONG)
	ENUMSF(err_set_info);

	ENUM(ERR_FRIEND_ADD_OK);
	ENUM(ERR_FRIEND_ADD_NULL);
	ENUM(ERR_FRIEND_ADD_TOO_LONG);
	ENUM(ERR_FRIEND_ADD_NO_MESSAGE);
	ENUM(ERR_FRIEND_ADD_OWN_KEY);
	ENUM(ERR_FRIEND_ADD_ALREADY_SENT);
	ENUM(ERR_FRIEND_ADD_BAD_CHECKSUM);
	ENUM(ERR_FRIEND_ADD_SET_NEW_NOSPAM);
	ENUM(ERR_FRIEND_ADD_MALLOC);
	ENUMSF(err_friend_add);

	ENUM(ERR_FRIEND_BY_PUBLIC_KEY_OK);
	ENUM(ERR_FRIEND_BY_PUBLIC_KEY_NULL);
	ENUM(ERR_FRIEND_BY_PUBLIC_KEY_NOT_FOUND);
	ENUMSF(err_friend_by_public_key);

	ENUM(ERR_FRIEND_GET_PUBLIC_KEY_OK);
	ENUM(ERR_FRIEND_GET_PUBLIC_KEY_FRIEND_NOT_FOUND);
	ENUMSF(err_friend_get_public_key);

	ENUM(ERR_FRIEND_GET_LAST_ONLINE_OK);
	ENUM(ERR_FRIEND_GET_LAST_ONLINE_FRIEND_NOT_FOUND);
	ENUMSF(err_friend_get_last_online);

	ENUM(ERR_FRIEND_QUERY_OK);
	ENUM(ERR_FRIEND_QUERY_NULL);
	ENUM(ERR_FRIEND_QUERY_FRIEND_NOT_FOUND);
	ENUMSF(err_friend_query);

	ENUM(ERR_SET_TYPING_OK);
	ENUM(ERR_SET_TYPING_FRIEND_NOT_FOUND);
	ENUMSF(err_set_typing);

	ENUM(ERR_FRIEND_SEND_MESSAGE_OK);
	ENUM(ERR_FRIEND_SEND_MESSAGE_NULL);
	ENUM(ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND);
	ENUM(ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED);
	ENUM(ERR_FRIEND_SEND_MESSAGE_SENDQ);
	ENUM(ERR_FRIEND_SEND_MESSAGE_TOO_LONG);
	ENUM(ERR_FRIEND_SEND_MESSAGE_EMPTY);
	ENUMSF(err_friend_send_message);

	FUNC(hash);

	ENUM(FILE_KIND_DATA);
	ENUM(FILE_KIND_AVATAR);
	ENUM(FILE_KIND_STICKER);
	ENUM(FILE_KIND_SHA1);
	ENUM(FILE_KIND_SHA256);
	// i don't understand why i expect ENUMSF(file_kind)
	// cause it is something that doesn't exist

	ENUM(FILE_CONTROL_RESUME);
	ENUM(FILE_CONTROL_PAUSE);
	ENUM(FILE_CONTROL_CANCEL);
	ENUMSF(file_control);

	ENUM(ERR_FILE_CONTROL_OK);
	ENUM(ERR_FILE_CONTROL_FRIEND_NOT_FOUND);
	ENUM(ERR_FILE_CONTROL_FRIEND_NOT_CONNECTED);
	ENUM(ERR_FILE_CONTROL_NOT_FOUND);
	ENUM(ERR_FILE_CONTROL_NOT_PAUSED);
	ENUM(ERR_FILE_CONTROL_DENIED);
	ENUM(ERR_FILE_CONTROL_ALREADY_PAUSED);
	ENUM(ERR_FILE_CONTROL_SENDQ);
	ENUMSF(err_file_control);

	ENUM(ERR_FILE_SEEK_OK);
	ENUM(ERR_FILE_SEEK_FRIEND_NOT_FOUND);
	ENUM(ERR_FILE_SEEK_FRIEND_NOT_CONNECTED);
	ENUM(ERR_FILE_SEEK_NOT_FOUND);
	ENUM(ERR_FILE_SEEK_DENIED);
	ENUM(ERR_FILE_SEEK_INVALID_POSITION);
	ENUM(ERR_FILE_SEEK_SENDQ);
	ENUMSF(err_file_seek);

	ENUM(ERR_FILE_GET_OK);
	ENUM(ERR_FILE_GET_NULL);
	ENUM(ERR_FILE_GET_FRIEND_NOT_FOUND);
	ENUM(ERR_FILE_GET_NOT_FOUND);
	ENUMSF(err_file_get);

	ENUM(ERR_FILE_BY_ID_OK);
	ENUM(ERR_FILE_BY_ID_NULL);
	ENUM(ERR_FILE_BY_ID_FRIEND_NOT_FOUND);
	ENUM(ERR_FILE_BY_ID_NOT_FOUND);
	ENUMSF(err_file_by_id);

	ENUM(ERR_FILE_SEND_OK);
	ENUM(ERR_FILE_SEND_NULL);
	ENUM(ERR_FILE_SEND_FRIEND_NOT_FOUND);
	ENUM(ERR_FILE_SEND_FRIEND_NOT_CONNECTED);
	ENUM(ERR_FILE_SEND_NAME_TOO_LONG);
	ENUM(ERR_FILE_SEND_TOO_MANY);
	ENUMSF(err_file_send);

	ENUM(ERR_FILE_SEND_CHUNK_OK);
	ENUM(ERR_FILE_SEND_CHUNK_NULL);
	ENUM(ERR_FILE_SEND_CHUNK_FRIEND_NOT_FOUND);
	ENUM(ERR_FILE_SEND_CHUNK_FRIEND_NOT_CONNECTED);
	ENUM(ERR_FILE_SEND_CHUNK_NOT_FOUND);
	ENUM(ERR_FILE_SEND_CHUNK_NOT_TRANSFERRING);
	ENUM(ERR_FILE_SEND_CHUNK_INVALID_LENGTH);
	ENUM(ERR_FILE_SEND_CHUNK_SENDQ);
	ENUM(ERR_FILE_SEND_CHUNK_WRONG_POSITION);
	ENUMSF(err_file_send_chunk);
}
