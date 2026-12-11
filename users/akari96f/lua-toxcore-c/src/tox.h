#pragma once

#include <lua.h>
#include <tox/tox.h>

void main_tox(lua_State *L);

typedef struct {
  lua_State *L;
  Tox *tox;
  int luaData;
  int selfRef;

  int self_connection_status;

  int friend_name;
  int friend_status_message;
  int friend_status;
  int friend_connection_status;
  int friend_typing;
  int friend_read_receipt;
  int friend_request;
  int friend_message;

  int file_recv_control;
  int file_chunk_request;
  int file_recv;
  int file_recv_chunk;

  int conference_invite;
  int conference_connected;
  int conference_message;
  int conference_title;
  int conference_peer_name;
  int conference_peer_list_changed;

  int friend_lossy_packet;
  int friend_lossless_packet;
} lTox;

static lTox *instances;
