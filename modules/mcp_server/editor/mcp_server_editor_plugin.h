/**************************************************************************/
/*  mcp_server_editor_plugin.h                                            */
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

#include "editor/plugins/editor_plugin.h"

#include "../hot_reload/hot_reload_manager.h"

// Editor plugin that manages the MCP server lifecycle.
// Starts the WebSocket server when the editor is ready, stops on exit.
// Also manages hot-reload file watching for MCP event push.
// Mirrors the GDScriptLanguageServer pattern.
class MCPServerEditorPlugin : public EditorPlugin {
	GDCLASS(MCPServerEditorPlugin, EditorPlugin);

	Thread thread;
	bool thread_running = false;
	bool start_attempted = false;
	bool started = false;

	bool use_thread = true;
	String host;
	int port = 6550;

	HotReloadManager hot_reload;

	static void thread_main(void *p_userdata);

	// Auto-create .mcp.json in project root if missing.
	void _ensure_mcp_json(const String &p_project_path);

private:
	void _notification(int p_what);

public:
	MCPServerEditorPlugin();
	void start();
	void stop();
};
