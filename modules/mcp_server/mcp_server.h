/**************************************************************************/
/*  mcp_server.h                                                          */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#pragma once

#include "mcp_prompt.h"
#include "mcp_resource.h"
#include "mcp_tool.h"

#include "core/io/json.h"
#include "core/io/tcp_server.h"
#include "core/object/object.h"
#include "core/os/mutex.h"
#include "core/os/thread.h"
#include "core/templates/hash_map.h"
#include "modules/websocket/websocket_peer.h"

// MCP (Model Context Protocol) Server for Godot.
// Accepts connections via WebSocket or stdio and processes JSON-RPC 2.0 messages.
// Tools registered with the server can be called by AI clients like Claude Code.
class MCPServer : public Object {
	GDCLASS(MCPServer, Object);

	static MCPServer *singleton;

	// Tool registry.
	HashMap<String, Ref<MCPTool>> tools;
	Mutex tools_mutex;

	// Resource registry.
	HashMap<String, Ref<MCPResource>> resources;
	Mutex resources_mutex;

	// Prompt registry.
	HashMap<String, Ref<MCPPrompt>> prompts;
	Mutex prompts_mutex;

	// WebSocket transport.
	Ref<TCPServer> tcp_server;
	struct WSClient {
		Ref<WebSocketPeer> ws;
		bool initialized = false;
	};
	HashMap<int, WSClient> ws_clients;
	int next_client_id = 1;
	bool ws_running = false;

	// Stdio transport.
	Thread stdio_thread;
	SafeFlag stdio_running;
	String stdio_buffer;

	// Protocol handling.
	String _process_message(const String &p_json);
	Dictionary _handle_initialize(const Dictionary &p_params, const Variant &p_id);
	Dictionary _handle_tools_list(const Dictionary &p_params, const Variant &p_id);
	Dictionary _handle_tools_call(const Dictionary &p_params, const Variant &p_id);
	Dictionary _handle_resources_list(const Dictionary &p_params, const Variant &p_id);
	Dictionary _handle_resources_read(const Dictionary &p_params, const Variant &p_id);
	Dictionary _handle_prompts_list(const Dictionary &p_params, const Variant &p_id);
	Dictionary _handle_prompts_get(const Dictionary &p_params, const Variant &p_id);
	Dictionary _handle_ping(const Variant &p_id);

	// Transport helpers.
	void _ws_poll();
	void _ws_accept_new_connections();
	void _ws_process_clients();
	void _send_ws(int p_client_id, const String &p_json);
	void _send_stdio(const String &p_json);

	static void _stdio_thread_func(void *p_userdata);

protected:
	static void _bind_methods();

public:
	static MCPServer *get_singleton() { return singleton; }

	Error start_websocket(int p_port = 6550, const String &p_bind = "127.0.0.1");
	Error start_stdio();
	void stop();

	// Call this from the main thread to process WebSocket connections.
	void poll(int p_limit_usec = 0);

	// Tool management.
	void register_tool(const Ref<MCPTool> &p_tool);
	void unregister_tool(const String &p_name);
	Array get_tool_list() const;

	// Resource management.
	void register_resource(const Ref<MCPResource> &p_resource);
	void unregister_resource(const String &p_uri);
	Array get_resource_list() const;

	// Prompt management.
	void register_prompt(const Ref<MCPPrompt> &p_prompt);
	void unregister_prompt(const String &p_name);
	Array get_prompt_list() const;

	// Send a notification to all connected clients.
	void send_notification(const String &p_method, const Variant &p_params);

	MCPServer();
	~MCPServer();
};
