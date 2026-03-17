/**************************************************************************/
/*  mcp_server_editor_plugin.cpp                                          */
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

#include "mcp_server_editor_plugin.h"

#include "../mcp_server.h"

#include "core/config/project_settings.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/os/os.h"
#include "editor/editor_log.h"
#include "editor/editor_node.h"
#include "editor/settings/editor_settings.h"

MCPServerEditorPlugin::MCPServerEditorPlugin() {
	set_process_internal(true);
}

void MCPServerEditorPlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_EXIT_TREE: {
			stop();
		} break;

		case NOTIFICATION_INTERNAL_PROCESS: {
			if (!start_attempted && EditorNode::get_singleton()->is_editor_ready()) {
				start_attempted = true;
				start();
			}

			if (started && !use_thread) {
				MCPServer::get_singleton()->poll();
			}

			// Poll hot-reload on main thread.
			if (started) {
				hot_reload.poll();
			}
		} break;

		case EditorSettings::NOTIFICATION_EDITOR_SETTINGS_CHANGED: {
			if (!EditorSettings::get_singleton()->check_changed_settings_in_group("network/mcp_server")) {
				break;
			}

			String remote_host = String(_EDITOR_GET("network/mcp_server/host"));
			int remote_port = (int)_EDITOR_GET("network/mcp_server/port");
			bool remote_use_thread = (bool)_EDITOR_GET("network/mcp_server/use_thread");

			if (remote_host != host || remote_port != port || remote_use_thread != use_thread) {
				stop();
				start();
			}
		} break;
	}
}

void MCPServerEditorPlugin::thread_main(void *p_userdata) {
	set_current_thread_safe_for_nodes(true);
	MCPServerEditorPlugin *self = static_cast<MCPServerEditorPlugin *>(p_userdata);
	while (self->thread_running) {
		MCPServer::get_singleton()->poll();
		OS::get_singleton()->delay_usec(50000); // 20 times per second.
	}
}

void MCPServerEditorPlugin::start() {
	if (!EditorSettings::get_singleton()->has_setting("network/mcp_server/host")) {
		_EDITOR_DEF("network/mcp_server/host", "127.0.0.1");
		_EDITOR_DEF("network/mcp_server/port", 6550);
		_EDITOR_DEF("network/mcp_server/use_thread", true);
	}

	host = String(_EDITOR_GET("network/mcp_server/host"));
	port = (int)_EDITOR_GET("network/mcp_server/port");
	use_thread = (bool)_EDITOR_GET("network/mcp_server/use_thread");

	const Error status = MCPServer::get_singleton()->start_websocket(port, host);
	if (status != OK) {
		EditorNode::get_log()->add_message("--- Failed to start MCP server on port " + itos(port) + " ---", EditorLog::MSG_TYPE_EDITOR);
		return;
	}

	EditorNode::get_log()->add_message("--- MCP server started on " + host + ":" + itos(port) + " ---", EditorLog::MSG_TYPE_EDITOR);

	if (use_thread) {
		thread_running = true;
		thread.start(MCPServerEditorPlugin::thread_main, this);
	}

	set_process_internal(!use_thread);
	started = true;

	// Start hot-reload file watcher.
	String project_path = ProjectSettings::get_singleton()->get_resource_path();
	if (!project_path.is_empty()) {
		hot_reload.start(project_path);

		// Auto-generate .mcp.json in project root so Claude Code can discover
		// the MCP server without any manual setup.
		_ensure_mcp_json(project_path);
	}
}

void MCPServerEditorPlugin::_ensure_mcp_json(const String &p_project_path) {
	String mcp_json_path = p_project_path.path_join(".mcp.json");

	// Only create if it doesn't already exist — never overwrite user edits.
	if (FileAccess::exists(mcp_json_path)) {
		return;
	}

	Dictionary godot_server;
	godot_server["type"] = "websocket";
	godot_server["url"] = "ws://" + host + ":" + itos(port);

	Dictionary servers;
	servers["godot"] = godot_server;

	Dictionary root;
	root["mcpServers"] = servers;

	String json_content = JSON::stringify(root, "  ");

	Ref<FileAccess> fa = FileAccess::open(mcp_json_path, FileAccess::WRITE);
	if (fa.is_valid()) {
		fa->store_string(json_content);
		fa->flush();
		EditorNode::get_log()->add_message("--- MCP: auto-generated .mcp.json in project root ---", EditorLog::MSG_TYPE_EDITOR);
	}
}

void MCPServerEditorPlugin::stop() {
	if (!started) {
		return;
	}

	if (use_thread && thread.is_started()) {
		thread_running = false;
		thread.wait_to_finish();
	}

	hot_reload.stop();

	MCPServer::get_singleton()->stop();
	started = false;
	EditorNode::get_log()->add_message("--- MCP server stopped ---", EditorLog::MSG_TYPE_EDITOR);
}
