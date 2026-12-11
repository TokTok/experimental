#!/usr/bin/env luajit

-- Log stuff that other users has sent you, for testing.
local log = true
-- Profile file name (relative to script lua file)
local profile = "echobot.tox"

-- BEGIN StackOverflow snippets
-- Source - https://stackoverflow.com/a/9140231
-- Posted by Michal Kottman
-- License - CC BY-SA 3.0
function string.fromhex(str)
	return (str:gsub('..', function (cc)
		return string.char(tonumber(cc, 16))
	end))
end
function string.tohex(str)
	return (str:gsub('.', function (c)
		return string.format('%02X', string.byte(c))
	end))
end
-- Source - https://stackoverflow.com/a/23535333
-- Posted by anthonygore, modified by community. See post 'Timeline' for change history
-- Retrieved 2026-05-09, License - CC BY-SA 4.0
-- Frankensteined with some answers on the post...
function script_path()
   local str = debug.getinfo(2, "S").source:sub(2)
   return str:match("@?(.*[/\\])") or "./"
end
-- END StackOverflow snippets

package.cpath = package.cpath..";../build/?.so;build/?.so;../_build/?.so;_build/?.so"
-- OSX, deprecated
package.cpath = package.cpath..";../build/?.dylib;build/?.dylib;./?.dylib;../_build/?.dylib;_build/?.dylib"
-- OSX, the new way
local OSX_PATH = "DerivedData/lua-toxcore-c/Build/Products/"
package.cpath = package.cpath..";../"..OSX_PATH.."Debug/?.so;../"..OSX_PATH.."Release/?.so"
	..";"..OSX_PATH.."Debug/?.so;"..OSX_PATH.."Release/?.so"

---@type toxcore
local tc = require "liblua_toxcore_c"
print("tc:", tc)
print("Running on:", ("%s.%s.%s"):format(
	tc.version_major(),
	tc.version_minor(),
	tc.version_patch()
))

if not tc.version_is_compatible(0, 2, 22) then
	print "Warning: Version is not the actively tested target, 0.2.22"
end

local err, opt = tc.options()
print("Options:", opt)
print("Tox Options new result:", tc.err_options_new_to_string(err))
assert(err == tc.ERR_OPTIONS_NEW_OK)

-- Profile loading
local f = io.open(script_path()..profile, "rb")
if f then
	print "Profile found, loading"
	if not opt:set_savedata_data(f:read("all")) then
		error "Failed to set the profile..."
	end
	opt:set_savedata_type(tc.SAVEDATA_TYPE_TOX_SAVE)
end

opt:set_log_callback(function(level, file, line, func, message)
	print(("[%s] %s:%s %s (%s)"):format(
		tc.log_level_to_string(level):sub(("TOX_LOG_LEVEL_"):len()+1),
		func, line, message, file
	))
end)
print "Successfully set the log callback"

local tox
err, tox = tc.tox(opt)
print("Tox new result:", tc.err_new_to_string(err))
assert(err == tc.ERR_NEW_OK)

print("My Tox ID:", tox:self_get_address():tohex())
tox:self_set_name("Echobot")
print("My name:", tox:self_get_name())
tox:self_set_status_message("Powered by Lua")
print("My status:", tox:self_get_status_message())
print(("I have %i friend(s)"):format(#tox:self_get_friend_list()))

local nodes = {
	{"85.143.221.42",						33445,	"DA4E4ED4B697F2E9B000EEFE3A34B554ACD3F45F5C96EAEA2516DD7FF9AF7B43"},
	{"2a04:ac00:1:9f00:5054:ff:fe01:becd",	33445,	"DA4E4ED4B697F2E9B000EEFE3A34B554ACD3F45F5C96EAEA2516DD7FF9AF7B43"},
	{"78.46.73.141",							33445,	"02807CF4F8BB8FB390CC3794BDF1E8449E9A8392C5D3F2200019DA9F1E812E46"},
	{"2a01:4f8:120:4091::3",					33445,	"02807CF4F8BB8FB390CC3794BDF1E8449E9A8392C5D3F2200019DA9F1E812E46"},
	{"tox.initramfs.io",						33445,	"3F0A45A268367C1BEA652F258C85F4A66DA76BCAA667A49E770BCC4917AB6A25"},
	{"205.185.115.131",						53,		"3091C6BEB2A993F1C6300C16549FABA67098FF3D62C6D253828B531470B53D68"},
	{"tox.kurnevsky.net",					33445,	"82EF82BA33445A1F91A7DB27189ECFC0C013E06E3DA71F588ED692BED625EC23"},
	{"188.225.9.167",						33445,	"1911341A83E02503AB1FD6561BD64AF3A9D6C3F12B5FBB656976B2E678644A67"},
	{"95.181.230.108",						33445,	"B5FFECB4E4C26409EBB88DB35793E7B39BFA3BA12AC04C096950CB842E3E130A"}
}

for _, node in pairs(nodes) do
	print("Bootstrapping to ", node[1])
	local suc, err = tox:bootstrap(node[1], node[2], node[3]:fromhex())
	if not suc then
		print("Bootstrap failure of ^", tc.err_bootstrap_to_string(err))
	end
end

local function save()
	print "Saving profile"
	local f = io.open(script_path()..profile, "wb")
	if not f then
		print "Cannot save profile, the file could not be opened in write mode..."
	else
		f:write(tox:get_savedata())
	end
end

tox:callback_self_connection_status(function(tox, connectionStatus, data)
	if not data or type(data) ~= "table" or data[1] ~= "Hello!" then
		print("Something corrupted the user_data! Got", data)
		os.exit(1)
	end
	print("Got connection: ", tc.connection_to_string(connectionStatus))
end)
tox:callback_friend_request(function(tox, pubKey, message, data)
	if log then
		print(("Got friend request by %s: %s"), pubKey:tohex(), message)
	end
	tox:friend_add_norequest(pubKey)
	save()
end)
tox:callback_friend_message(function(tox, fid, type, message)
	if log then
		print(("Got a %s message by %i: %s"):format(tc.message_type_to_string(type), fid, message))
	end
	tox:friend_send_message(fid, type, message)
	save() -- please save on these callbacks
end)

print "Looping!"
local _, err = pcall(function()
	while true do
		tc.msleep(tox:iteration_interval())
		tox:iterate({"Hello!"})
	end
end)

print("Shutting down due to: ", err)

save()

tox = nil
collectgarbage() -- just in case, runtime should GC on quit though
