/**************************************************************************/
/*  mcp_server.cpp                                                        */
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

#include "mcp_server.h"

#include "core/object/class_db.h"
#include "mcp_protocol.h"

#include "core/os/os.h"

#include <cstdio>

MCPServer *MCPServer::singleton = nullptr;

MCPServer::MCPServer() {
	singleton = this;
}

MCPServer::~MCPServer() {
	stop();
	if (singleton == this) {
		singleton = nullptr;
	}
}

void MCPServer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("start_websocket", "port", "bind"), &MCPServer::start_websocket, DEFVAL(6550), DEFVAL("127.0.0.1"));
	ClassDB::bind_method(D_METHOD("start_stdio"), &MCPServer::start_stdio);
	ClassDB::bind_method(D_METHOD("stop"), &MCPServer::stop);
	ClassDB::bind_method(D_METHOD("poll", "limit_usec"), &MCPServer::poll, DEFVAL(0));
	ClassDB::bind_method(D_METHOD("register_tool", "tool"), &MCPServer::register_tool);
	ClassDB::bind_method(D_METHOD("unregister_tool", "name"), &MCPServer::unregister_tool);
	ClassDB::bind_method(D_METHOD("send_notification", "method", "params"), &MCPServer::send_notification);
}

// --- WebSocket Transport ---

Error MCPServer::start_websocket(int p_port, const String &p_bind) {
	tcp_server.instantiate();
	Error err = tcp_server->listen(p_port, p_bind);
	if (err != OK) {
		tcp_server.unref();
		ERR_FAIL_V_MSG(err, "MCPServer: Failed to listen on port " + itos(p_port));
	}
	ws_running = true;
	print_line("MCPServer: WebSocket listening on " + p_bind + ":" + itos(p_port));
	return OK;
}

void MCPServer::_ws_accept_new_connections() {
	while (tcp_server.is_valid() && tcp_server->is_connection_available()) {
		Ref<StreamPeerTCP> tcp_peer = tcp_server->take_connection();
		if (tcp_peer.is_null()) {
			continue;
		}

		Ref<WebSocketPeer> ws_peer = Ref<WebSocketPeer>(WebSocketPeer::create());

		// Accept the TCP connection as a WebSocket.
		ws_peer->accept_stream(tcp_peer);

		int id = next_client_id++;
		WSClient client;
		client.ws = ws_peer;
		client.initialized = false;
		ws_clients[id] = client;
	}
}

void MCPServer::_ws_process_clients() {
	Vector<int> to_remove;

	for (KeyValue<int, WSClient> &E : ws_clients) {
		int id = E.key;
		WSClient &client = E.value;

		client.ws->poll();

		WebSocketPeer::State state = client.ws->get_ready_state();

		if (state == WebSocketPeer::STATE_CLOSED) {
			to_remove.push_back(id);
			continue;
		}

		if (state != WebSocketPeer::STATE_OPEN) {
			continue;
		}

		while (client.ws->get_available_packet_count() > 0) {
			const uint8_t *data;
			int size;
			Error err = client.ws->get_packet(&data, size);
			if (err != OK) {
				continue;
			}

			String message = String::utf8((const char *)data, size);
			String response = _process_message(message);
			if (!response.is_empty()) {
				_send_ws(id, response);
			}
		}
	}

	for (int id : to_remove) {
		ws_clients.erase(id);
	}
}

void MCPServer::_send_ws(int p_client_id, const String &p_json) {
	if (!ws_clients.has(p_client_id)) {
		return;
	}

	CharString utf8 = p_json.utf8();
	ws_clients[p_client_id].ws->put_packet((const uint8_t *)utf8.get_data(), utf8.length());
}

void MCPServer::_ws_poll() {
	if (!ws_running || tcp_server.is_null()) {
		return;
	}
	_ws_accept_new_connections();
	_ws_process_clients();
}

void MCPServer::poll(int p_limit_usec) {
	_ws_poll();
}

// --- Stdio Transport ---

Error MCPServer::start_stdio() {
	stdio_running.set();
	stdio_thread.start(_stdio_thread_func, this);
	print_line("MCPServer: stdio transport started");
	return OK;
}

void MCPServer::_stdio_thread_func(void *p_userdata) {
	MCPServer *self = static_cast<MCPServer *>(p_userdata);

	// Read JSON-RPC messages from stdin, one per line.
	char buf[4096];
	String line_buffer;

	while (self->stdio_running.is_set()) {
		// Non-blocking read attempt.
		if (fgets(buf, sizeof(buf), stdin) == nullptr) {
			if (feof(stdin)) {
				break;
			}
			OS::get_singleton()->delay_usec(10000); // 10ms
			continue;
		}

		line_buffer += String::utf8(buf);

		// Process complete lines.
		while (line_buffer.contains("\n")) {
			int newline_pos = line_buffer.find("\n");
			String line = line_buffer.substr(0, newline_pos).strip_edges();
			line_buffer = line_buffer.substr(newline_pos + 1);

			if (line.is_empty()) {
				continue;
			}

			String response = self->_process_message(line);
			if (!response.is_empty()) {
				self->_send_stdio(response);
			}
		}
	}
}

void MCPServer::_send_stdio(const String &p_json) {
	CharString utf8 = (p_json + "\n").utf8();
	fwrite(utf8.get_data(), 1, utf8.length(), stdout);
	fflush(stdout);
}

// --- Stop ---

void MCPServer::stop() {
	// Stop stdio.
	if (stdio_running.is_set()) {
		stdio_running.clear();
		if (stdio_thread.is_started()) {
			stdio_thread.wait_to_finish();
		}
	}

	// Stop WebSocket.
	ws_running = false;
	ws_clients.clear();
	if (tcp_server.is_valid()) {
		tcp_server->stop();
		tcp_server.unref();
	}
}

// --- Protocol Message Processing ---

String MCPServer::_process_message(const String &p_json) {
	Variant parsed = JSON::parse_string(p_json);
	if (parsed.get_type() != Variant::DICTIONARY) {
		Dictionary error_resp = MCPProtocol::make_error_response(Variant(), MCPProtocol::PARSE_ERROR, "Parse error");
		return JSON::stringify(error_resp);
	}

	Dictionary msg = parsed;

	// Validate JSON-RPC 2.0.
	if (!msg.has("jsonrpc") || String(msg["jsonrpc"]) != "2.0") {
		Dictionary error_resp = MCPProtocol::make_error_response(msg.get("id", Variant()), MCPProtocol::INVALID_REQUEST, "Invalid JSON-RPC version");
		return JSON::stringify(error_resp);
	}

	String method = msg.get("method", "");
	Variant id = msg.get("id", Variant());
	Dictionary params = msg.get("params", Dictionary());

	// Notifications (no id) — don't send a response.
	if (id.get_type() == Variant::NIL) {
		// Handle known notifications.
		if (method == "notifications/initialized") {
			// Client acknowledged initialization — nothing to do.
		}
		return "";
	}

	Dictionary response;

	if (method == "initialize") {
		response = _handle_initialize(params, id);
	} else if (method == "ping") {
		response = _handle_ping(id);
	} else if (method == "tools/list") {
		response = _handle_tools_list(params, id);
	} else if (method == "tools/call") {
		response = _handle_tools_call(params, id);
	} else if (method == "resources/list") {
		response = _handle_resources_list(params, id);
	} else if (method == "resources/read") {
		response = _handle_resources_read(params, id);
	} else if (method == "prompts/list") {
		response = _handle_prompts_list(params, id);
	} else if (method == "prompts/get") {
		response = _handle_prompts_get(params, id);
	} else {
		response = MCPProtocol::make_error_response(id, MCPProtocol::METHOD_NOT_FOUND, "Method not found: " + method);
	}

	return JSON::stringify(response);
}

Dictionary MCPServer::_handle_initialize(const Dictionary &p_params, const Variant &p_id) {
	Dictionary result = MCPProtocol::make_initialize_result();
	return MCPProtocol::make_response(p_id, result);
}

Dictionary MCPServer::_handle_ping(const Variant &p_id) {
	Dictionary result;
	return MCPProtocol::make_response(p_id, result);
}

Dictionary MCPServer::_handle_tools_list(const Dictionary &p_params, const Variant &p_id) {
	Array tool_descriptions;

	tools_mutex.lock();
	for (const KeyValue<String, Ref<MCPTool>> &E : tools) {
		const Ref<MCPTool> &tool = E.value;
		Dictionary desc = MCPProtocol::make_tool_description(
				tool->get_name(),
				tool->get_description(),
				tool->get_input_schema());
		tool_descriptions.push_back(desc);
	}
	tools_mutex.unlock();

	Dictionary result = MCPProtocol::make_tools_list_result(tool_descriptions);
	return MCPProtocol::make_response(p_id, result);
}

Dictionary MCPServer::_handle_tools_call(const Dictionary &p_params, const Variant &p_id) {
	String tool_name = p_params.get("name", "");
	Dictionary arguments = p_params.get("arguments", Dictionary());

	tools_mutex.lock();
	Ref<MCPTool> tool;
	if (tools.has(tool_name)) {
		tool = tools[tool_name];
	}
	tools_mutex.unlock();

	if (tool.is_null()) {
		return MCPProtocol::make_error_response(p_id, MCPProtocol::INVALID_PARAMS, "Unknown tool: " + tool_name);
	}

	Dictionary tool_result = tool->execute(arguments);

	// Convert tool result to MCP content format.
	Array content;
	String result_json = JSON::stringify(tool_result);
	content.push_back(MCPProtocol::make_text_content(result_json));

	bool is_error = tool_result.has("error");
	Dictionary result = MCPProtocol::make_tool_result(content, is_error);
	return MCPProtocol::make_response(p_id, result);
}

Dictionary MCPServer::_handle_resources_list(const Dictionary &p_params, const Variant &p_id) {
	Array resource_descriptions;

	resources_mutex.lock();
	for (const KeyValue<String, Ref<MCPResource>> &E : resources) {
		resource_descriptions.push_back(E.value->to_description());
	}
	resources_mutex.unlock();

	Dictionary result;
	result["resources"] = resource_descriptions;
	return MCPProtocol::make_response(p_id, result);
}

Dictionary MCPServer::_handle_resources_read(const Dictionary &p_params, const Variant &p_id) {
	String uri = p_params.get("uri", "");

	resources_mutex.lock();
	Ref<MCPResource> resource;
	if (resources.has(uri)) {
		resource = resources[uri];
	}
	resources_mutex.unlock();

	if (resource.is_null()) {
		return MCPProtocol::make_error_response(p_id, MCPProtocol::INVALID_PARAMS, "Unknown resource: " + uri);
	}

	Dictionary read_result = resource->read();
	String content_json = JSON::stringify(read_result);

	Array contents;
	Dictionary content_item;
	content_item["uri"] = uri;
	content_item["mimeType"] = resource->get_mime_type();
	content_item["text"] = content_json;
	contents.push_back(content_item);

	Dictionary result;
	result["contents"] = contents;
	return MCPProtocol::make_response(p_id, result);
}

// --- Prompts Protocol ---

Dictionary MCPServer::_handle_prompts_list(const Dictionary &p_params, const Variant &p_id) {
	Array prompt_descriptions;

	prompts_mutex.lock();
	for (const KeyValue<String, Ref<MCPPrompt>> &E : prompts) {
		prompt_descriptions.push_back(E.value->to_description());
	}
	prompts_mutex.unlock();

	Dictionary result;
	result["prompts"] = prompt_descriptions;
	return MCPProtocol::make_response(p_id, result);
}

Dictionary MCPServer::_handle_prompts_get(const Dictionary &p_params, const Variant &p_id) {
	String prompt_name = p_params.get("name", "");
	Dictionary arguments = p_params.get("arguments", Dictionary());

	prompts_mutex.lock();
	Ref<MCPPrompt> prompt;
	if (prompts.has(prompt_name)) {
		prompt = prompts[prompt_name];
	}
	prompts_mutex.unlock();

	if (prompt.is_null()) {
		return MCPProtocol::make_error_response(p_id, MCPProtocol::INVALID_PARAMS, "Unknown prompt: " + prompt_name);
	}

	Dictionary prompt_result = prompt->get_prompt(arguments);
	return MCPProtocol::make_response(p_id, prompt_result);
}

// --- Tool Management ---

void MCPServer::register_tool(const Ref<MCPTool> &p_tool) {
	ERR_FAIL_COND(p_tool.is_null());
	ERR_FAIL_COND(p_tool->get_name().is_empty());

	tools_mutex.lock();
	tools[p_tool->get_name()] = p_tool;
	tools_mutex.unlock();
}

void MCPServer::unregister_tool(const String &p_name) {
	tools_mutex.lock();
	tools.erase(p_name);
	tools_mutex.unlock();
}

Array MCPServer::get_tool_list() const {
	Array list;
	for (const KeyValue<String, Ref<MCPTool>> &E : tools) {
		list.push_back(E.key);
	}
	return list;
}

// --- Resource Management ---

void MCPServer::register_resource(const Ref<MCPResource> &p_resource) {
	ERR_FAIL_COND(p_resource.is_null());
	ERR_FAIL_COND(p_resource->get_uri().is_empty());

	resources_mutex.lock();
	resources[p_resource->get_uri()] = p_resource;
	resources_mutex.unlock();
}

void MCPServer::unregister_resource(const String &p_uri) {
	resources_mutex.lock();
	resources.erase(p_uri);
	resources_mutex.unlock();
}

Array MCPServer::get_resource_list() const {
	Array list;
	for (const KeyValue<String, Ref<MCPResource>> &E : resources) {
		list.push_back(E.key);
	}
	return list;
}

// --- Prompt Management ---

void MCPServer::register_prompt(const Ref<MCPPrompt> &p_prompt) {
	ERR_FAIL_COND(p_prompt.is_null());
	ERR_FAIL_COND(p_prompt->get_name().is_empty());

	prompts_mutex.lock();
	prompts[p_prompt->get_name()] = p_prompt;
	prompts_mutex.unlock();
}

void MCPServer::unregister_prompt(const String &p_name) {
	prompts_mutex.lock();
	prompts.erase(p_name);
	prompts_mutex.unlock();
}

Array MCPServer::get_prompt_list() const {
	Array list;
	for (const KeyValue<String, Ref<MCPPrompt>> &E : prompts) {
		list.push_back(E.key);
	}
	return list;
}

void MCPServer::send_notification(const String &p_method, const Variant &p_params) {
	Dictionary notification = MCPProtocol::make_notification(p_method, p_params);
	String json = JSON::stringify(notification);

	// Send to all WebSocket clients.
	for (const KeyValue<int, WSClient> &E : ws_clients) {
		if (E.value.ws->get_ready_state() == WebSocketPeer::STATE_OPEN) {
			_send_ws(E.key, json);
		}
	}

	// Send to stdio if active.
	if (stdio_running.is_set()) {
		_send_stdio(json);
	}
}
