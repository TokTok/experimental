---@meta lua_toxcore_c

---@diagnostic disable: missing-return
---@class toxcore
tc = {}

-- ===============================
-- === log_level
-- ===============================

tc.LOG_LEVEL_TRACE = 0
tc.LOG_LEVEL_DEBUG = 1
tc.LOG_LEVEL_INFO = 2
tc.LOG_LEVEL_WARNING = 3
tc.LOG_LEVEL_ERROR = 4
---@param val integer
---@return string
function tc.log_level_to_string(val) end

-- ===============================
-- === options
-- ===============================

---@class Tox_Options
opt = {}

-- TODO: More options

---@return integer
function opt:get_savedata_type() end
---@param val integer
function opt:set_savedata_type(val) end

---@return string
function opt:get_savedata_data() end
---@param val string
function opt:set_savedata_data(val) end

---@param fun fun(level: integer, file: string, line: integer, func: string, message: string)
function opt:set_log_callback(fun) end

-- TODO: Experimental options

-- TODO: default
-- TODO: copy

-- === tc

tc.PROXY_TYPE_NONE = 0
tc.PROXY_TYPE_HTTP = 1
tc.PROXY_TYPE_SOCKS5 = 2
---@param val integer
---@return string
function tc.proxy_type_to_string(val) end

tc.SAVEDATA_TYPE_NONE = 0
tc.SAVEDATA_TYPE_TOX_SAVE = 1
tc.SAVEDATA_TYPE_SECRET_KEY = 2
---@param val integer
---@return string
function tc.savedata_type_to_string(val) end

tc.ERR_OPTIONS_NEW_OK = 0
tc.ERR_OPTIONS_NEW_MALLOC= 1
---@param val integer
---@return string
function tc.err_options_new_to_string(val) end

---@return integer err ERR_OPTIONS_NEW
---@return Tox_Options opt
function tc.options() end

-- ===============================
-- === tox
-- ===============================

---@class Tox
tox = {}

function tox:kill() end

---@return integer size
function tox:get_savedata_size() end
---@return string data
function tox:get_savedata() end

---@param host string
---@param port integer
---@param public_key string in bytes (not hex)
---@return boolean suc
---@return integer err ERR_BOOTSTRAP
function tox:bootstrap(host, port, public_key) end

---@param host string
---@param port integer
---@param public_key string in bytes (not hex)
---@return boolean suc
---@return integer err ERR_BOOTSTRAP
function tox:add_tcp_relay(host, port, public_key) end

---@return integer Tox_Connection
function tox:self_get_connection_status() end
---@param fun fun(tox: Tox, connection_status: integer, userdata: any)
function tox:callback_self_connection_status(fun) end

---@return integer interval in milliseconds
function tox:iteration_interval() end
---@param userdata any?
function tox:iterate(userdata) end

---@return string address Tox ID in bytes (not hex)
function tox:self_get_address() end

---@param val string NoSpam in bytes (not hex)
function tox:self_set_nospam(val) end
---@return string NoSpam in bytes (not hex)
function tox:self_get_nospam() end

---@return string public_key in bytes (not hex)
function tox:self_get_public_key() end
---@return string secret_key in bytes (not hex)
function tox:self_get_secret_key() end

---@param val string
---@return boolean suc
---@return integer err ERR_SET_INFO
function tox:self_set_name(val) end
---@return string
function tox:self_get_name() end

---@param val string
---@return boolean suc
---@return integer err
function tox:self_set_status_message(val) end
---@return string
function tox:self_get_status_message() end

---@param val integer
function tox:self_set_status(val) end
---@return integer
function tox:self_get_status() end

---@param address string in bytes (not hex)
---@param message string
function tox:friend_add(address, message) end

---@param address string in bytes (not hex)
function tox:friend_add_norequest(address) end

---@param friend_number integer
function tox:friend_delete(friend_number) end

---@param public_key string in bytes (not hex)
function tox:friend_by_public_key(public_key) end

---@param friend_number integer
function tox:friend_exists(friend_number) end

---@return table<integer>
function tox:self_get_friend_list() end

---@param friend_number integer
---@return boolean suclp
---@return integer err ERR_FRIEND_GET_PUBLIC_KEY
---@return string public_key in bytes (not hex)
function tox:friend_get_public_key(friend_number) end

---@param friend_number integer
---@return integer err ERR_FRIEND_QUERY
---@return integer last_online
function tox:friend_get_last_online(friend_number) end

---@param friend_number integer
---@return boolean suc
---@return integer err ERR_FRIEND_QUERY
---@return string
function tox:friend_get_name(friend_number) end
---@param fun fun(tox: Tox, friend_number: integer, name: string, userdata: any)
function tox:callback_friend_name(fun) end

---@param friend_number integer
---@return boolean suc
---@return integer err ERR_FRIEND_QUERY
---@return string
function tox:friend_get_status_message(friend_number) end
---@param fun fun(tox: Tox, friend_number: integer, status_message: string, userdata: any)
function tox:callback_friend_status_message(fun) end

---@param friend_number integer
---@return boolean suc
---@return integer err ERR_FRIEND_QUERY
---@return integer USER_STATUS
function tox:friend_get_status(friend_number) end
---@param fun fun(tox: Tox, friend_number: integer, status: integer, userdata: any)
function tox:callback_friend_status(fun) end

---@param friend_number integer
---@return integer err ERR_FRIEND_QUERY
---@return boolean typing
function tox:friend_get_typing(friend_number) end
---@param fun fun(tox: Tox, friend_number: integer, typing: boolean, userdata: any)
function tox:callback_friend_typing(fun) end
---@param friend_number integer
---@param typing boolean
---@return integer err ERR_SET_TYPING
function tox:self_set_typing(friend_number, typing) end

---@param friend_number integer
---@param message_type integer MESSAGE_TYPE
---@param message string
---@return integer err ERR_FRIEND_SEND_MESSAGE
---@return integer friend_message_id do not rely on this for database
function tox:friend_send_message(friend_number, message_type, message) end
---@param fun fun(tox: Tox, friend_number: integer, friend_message_id: integer, userdata: any)
function tox:callback_friend_read_receipt(fun) end

---@param fun fun(tox: Tox, public_key: string, message: string, userdata: any)
function tox:callback_friend_request(fun) end

---@param fun fun(tox: Tox, friend_number: integer, type: integer, message: string, userdata: any)
function tox:callback_friend_message(fun) end

---@param friend_number integer
---@param file_number integer
---@param control integer FILE_CONTROL
---@return boolean suc
---@return integer err ERR_FILE_CONTROL
function tox:file_control(friend_number, file_number, control) end
---@param fun fun(tox: Tox, friend_number: integer, file_number: integer, control: integer, userdata: any)
function tox:callback_file_recv_control(fun) end

---@param friend_number integer
---@param file_number integer
---@param position integer
---@return boolean suc
---@return integer err ERR_FILE_SEEK
function tox:file_seek(friend_number, file_number, position) end

---@param friend_number integer
---@param file_number integer
---@return boolean suc
---@return integer err ERR_FILE_GET
function tox:file_get_file_id(friend_number, file_number) end

---@param friend_number integer
---@param file_id string in bytes (not hex)
---@return integer err ERR_FILE_BY_ID
---@return integer file_number
function tox:file_by_id(friend_number, file_id) end

---@param friend_number integer
---@param kind integer FILE_KIND
---@param file_size integer
---@param file_id string of file_id_length
---@param filename string
---@return integer err ERR_FILE_SEND
---@return integer file_number
function tox:file_send(friend_number, kind, file_size, file_id, filename) end

---@param friend_number integer
---@param position integer
---@param data string
---@return boolean suc
---@return integer err ERR_FILE_SEND_CHUNK
function tox:file_send_chunk(friend_number, file_number, position, data) end

---@param fun fun(tox: Tox, friend_number: integer, file_number: integer, position: integer, length: integer, userdata: any)
function tox:callback_file_chunk_request(fun) end

---@param fun fun(tox: Tox, friend_number: integer, file_number: integer, kind: integer, file_size: integer, filename: string, userdata: any)
function tox:callback_file_recv(fun) end

---@param fun fun(tox: Tox, friend_number: integer, file_number: integer, position: integer, data: string, userdata: any)
function tox:callback_file_recv_chunk(fun) end

-- === tc

---@return integer major
function tc.version_major() end
---@return integer minor
function tc.version_minor() end
---@return integer patch
function tc.version_patch() end
---@param major integer
---@param minor integer
---@param patch integer
function tc.version_is_compatible(major, minor, patch) end

---@return integer
function tc.public_key_size() end
---@return integer
function tc.secret_key_size() end
---@return integer
function tc.dht_id_size() end
---@return integer
function tc.conference_uid_size() end
---@return integer
function tc.conference_id_size() end
---@return integer
function tc.nospam_size() end
---@return integer
function tc.address_size() end

---@return integer
function tc.max_name_length() end
---@return integer
function tc.max_status_message_length() end
---@return integer
function tc.max_friend_request_length() end
---@return integer
function tc.max_message_length() end
---@return integer
function tc.max_custom_packet_size() end
---@return integer
function tc.hash_length() end
---@return integer
function tc.file_id_length() end
---@return integer
function tc.max_filename_length() end
---@return integer
function tc.max_hostname_length() end

tc.USER_STATUS_NONE = 0
tc.USER_STATUS_AWAY = 1
tc.USER_STATUS_BUSY = 2
---@param val integer
---@return string
function tc.user_status_to_string(val) end

tc.MESSAGE_TYPE_NORMAL = 0
tc.MESSAGE_TYPE_ACTION = 1
---@param val integer
---@return string
function tc.message_type_to_string(val) end

tc.ERR_NEW_OK = 0
tc.ERR_NEW_NULL = 1
tc.ERR_NEW_MALLOC = 2
tc.ERR_NEW_PORT_ALLOC = 3
tc.ERR_NEW_PROXY_BAD_TYPE = 4
tc.ERR_NEW_PROXY_BAD_HOST = 5
tc.ERR_NEW_PROXY_BAD_PORT = 6
tc.ERR_NEW_PROXY_NOT_FOUND = 7
tc.ERR_NEW_LOAD_ENCRYPTED = 8
tc.ERR_NEW_LOAD_BAD_FORMAT = 9
---@param val integer
---@return string
function tc.err_new_to_string(val) end

---@param opt Tox_Options
---@return integer err ERR_NEW
---@return Tox tox
function tc.tox(opt) end

tc.ERR_BOOTSTRAP_OK = 0
tc.ERR_BOOTSTRAP_NULL = 1
tc.ERR_BOOTSTRAP_BAD_HOST = 2
tc.ERR_BOOTSTRAP_BAD_PORT = 3
---@param val integer
---@return string
function tc.err_bootstrap_to_string(val) end

tc.CONNECTION_NONE = 0
tc.CONNECTION_TCP = 1
tc.CONNECTION_UDP = 2
---@param val integer
---@return string
function tc.connection_to_string(val) end

tc.ERR_SET_INFO_OK = 0
tc.ERR_SET_INFO_NULL = 1
tc.ERR_SET_INFO_TOO_LONG = 2
---@param val integer
---@return string
function tc.err_set_info_to_string(val) end

tc.ERR_FRIEND_ADD_OK = 0
tc.ERR_FRIEND_ADD_NULL = 1
tc.ERR_FRIEND_ADD_TOO_LONG = 2
tc.ERR_FRIEND_ADD_NO_MESSAGE = 3
tc.ERR_FRIEND_ADD_OWN_KEY = 4
tc.ERR_FRIEND_ADD_ALREADY_SENT = 5
tc.ERR_FRIEND_ADD_BAD_CHECKSUM = 6
tc.ERR_FRIEND_ADD_SET_NEW_NOSPAM = 7
tc.ERR_FRIEND_ADD_MALLOC = 8
---@param val integer
---@return string
function tc.err_friend_add_to_string(val) end

tc.ERR_FRIEND_BY_PUBLIC_KEY_OK = 0
tc.ERR_FRIEND_BY_PUBLIC_KEY_NULL = 1
tc.ERR_FRIEND_BY_PUBLIC_KEY_NOT_FOUND = 2
---@param val integer
---@return string
function tc.err_friend_by_public_key_to_string(val) end

tc.ERR_FRIEND_GET_PUBLIC_KEY_OK = 0
tc.ERR_FRIEND_GET_PUBLIC_KEY_FRIEND_NOT_FOUND = 1
---@param val integer
---@return string
function tc.err_friend_get_public_key_to_string(val) end

tc.ERR_FRIEND_GET_LAST_ONLINE_OK = 0
tc.ERR_FRIEND_GET_LAST_ONLINE_FRIEND_NOT_FOUND = 1
---@param val integer
---@return string
function tc.err_friend_get_lsat_online_to_string(val) end

tc.ERR_FRIEND_QUERY_OK = 0
tc.ERR_FRIEND_QUERY_NULL = 1
tc.ERR_FRIEND_QUERY_FRIEND_NOT_FOUND = 2

tc.ERR_SET_TYPING_OK = 0
tc.ERR_SET_TYPING_FRIEND_NOT_FOUND = 1
---@param val integer
---@return string
function tc.err_set_typing_to_string(val) end

tc.ERR_FRIEND_SEND_MESSAGE_OK = 0
tc.ERR_FRIEND_SEND_MESSAGE_NULL = 1
tc.ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_FOUND = 2
tc.ERR_FRIEND_SEND_MESSAGE_FRIEND_NOT_CONNECTED = 3
tc.ERR_FRIEND_SEND_MESSAGE_SENDQ = 4
tc.ERR_FRIEND_SEND_MESSAGE_TOO_LONG = 5
tc.ERR_FRIEND_SEND_MESSAGE_EMPTY = 6

---@param data string
---@return string? hash
function tc.hash(data) end

tc.FILE_KIND_DATA = 0
tc.FILE_KIND_AVATAR = 1
tc.FILE_KIND_STICKER = 2
tc.FILE_KIND_SHA1 = 3
tc.FILE_KIND_SHA256 = 4

tc.FILE_CONTROL_RESUME = 0
tc.FILE_CONTROL_PAUSE = 1
tc.FILE_CONTROL_CANCEL = 2
---@param val integer
---@return string
function tc.file_control_to_string(val) end

tc.ERR_FILE_CONTROL_OK = 0
tc.ERR_FILE_CONTROL_FRIEND_NOT_FOUND = 1
tc.ERR_FILE_CONTROL_FRIEND_NOT_CONNECTED = 2
tc.ERR_FILE_CONTROL_NOT_FOUND = 3
tc.ERR_FILE_CONTROL_NOT_PAUSED = 4
tc.ERR_FILE_CONTROL_DENIED = 5
tc.ERR_FILE_CONTROL_ALREADY_PAUSED = 6
tc.ERR_FILE_CONTROL_SENQD = 7
---@param val integer
---@return string
function tc.err_file_control_to_string(val) end

tc.ERR_FILE_SEEK_OK = 0
tc.ERR_FILE_SEEK_FRIEND_NOT_FOUND = 1
tc.ERR_FILE_SEEK_FRIEND_NOT_CONNECTED = 2
tc.ERR_FILE_SEEK_NOT_FOUND = 3
tc.ERR_FILE_SEEK_DENIED = 4
tc.ERR_FILE_SEEK_INVALID_POSITION = 5
tc.ERR_FILE_SEEK_SENDQ = 6
---@param val integer
---@return string
function tc.err_file_seek_to_string(val) end

tc.ERR_FILE_GET_OK = 0
tc.ERR_FILE_GET_NULL = 1
tc.ERR_FILE_GET_FRIEND_NOT_FOUND = 2
tc.ERR_FILE_GET_NOT_FOUND = 3
---@param val integer
---@return string
function tc.err_file_get_to_string(val) end

tc.ERR_FILE_BY_ID_OK = 0
tc.ERR_FILE_BY_ID_NULL = 1
tc.ERR_FILE_BY_ID_FRIEND_NOT_FOUND = 2
tc.ERR_FILE_BY_ID_NOT_FOUND = 3
---@param val integer
---@return string
function tc.err_file_by_id_to_string(val) end

tc.ERR_FILE_SEND_OK = 0
tc.ERR_FILE_SEND_NULL = 1
tc.ERR_FILE_SEND_FRIEND_NOT_FOUND = 2
tc.ERR_FILE_SEND_FRIEND_NOT_CONNECTED = 3
tc.ERR_FILE_SEND_NAME_TOO_LONG = 4
tc.ERR_FILE_SEND_TOO_MANY = 5
---@param val integer
---@return string
function tc.err_file_send_to_string(val) end

tc.ERR_FILE_SEND_CHUNK_OK = 0
tc.ERR_FILE_SEND_CHUNK_NULL = 1
tc.ERR_FILE_SEND_CHUNK_FRIEND_NOT_FOUND = 2
tc.ERR_FILE_SEND_CHUNK_FRIEND_NOT_CONNECTED = 3
tc.ERR_FILE_SEND_CHUNK_NOT_FOUND = 4
tc.ERR_FILE_SEND_CHUNK_NOT_TRANSFERRING = 5
tc.ERR_FILE_SEND_CHUNK_INVALID_LENGTH = 6
tc.ERR_FILE_SEND_CHUNK_SENDQ = 7
tc.ERR_FILE_SEND_CHUNK_WRONG_POSITION = 8
