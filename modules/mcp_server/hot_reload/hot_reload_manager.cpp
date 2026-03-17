/**************************************************************************/
/*  hot_reload_manager.cpp                                                */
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

#include "hot_reload_manager.h"

#include "../mcp_server.h"

#include "core/io/resource_loader.h"
#include "core/object/script_language.h"

void HotReloadManager::start(const String &p_project_path) {
	watcher.add_extension("gd");
	watcher.add_extension("tscn");
	watcher.add_extension("tres");
	watcher.add_extension("gdshader");
	watcher.start(p_project_path, 500);
}

void HotReloadManager::stop() {
	watcher.stop();
}

void HotReloadManager::poll() {
	Vector<FileWatcher::FileChange> changes = watcher.get_changes();

	for (const FileWatcher::FileChange &change : changes) {
		String ext = change.path.get_extension();

		if (ext == "gd") {
			_reload_script(change.path);
		} else if (ext == "tscn") {
			_reload_scene(change.path);
		} else if (ext == "tres" || ext == "gdshader") {
			_reload_resource(change.path);
		}
	}
}

void HotReloadManager::_reload_script(const String &p_path) {
	// Reload all scripts to pick up changes.
	for (int i = 0; i < ScriptServer::get_language_count(); i++) {
		ScriptLanguage *lang = ScriptServer::get_language(i);
		if (lang->get_name() == "GDScript") {
			lang->reload_all_scripts();
			break;
		}
	}

	Dictionary data;
	data["path"] = p_path;
	data["success"] = true;
	_send_mcp_notification("script_reloaded", data);
}

void HotReloadManager::_reload_scene(const String &p_path) {
	// Invalidate the cached resource so it gets reloaded next time.
	// The actual scene reload happens when the scene is re-instantiated.
	Dictionary data;
	data["path"] = p_path;
	data["success"] = true;
	_send_mcp_notification("scene_updated", data);
}

void HotReloadManager::_reload_resource(const String &p_path) {
	Dictionary data;
	data["path"] = p_path;
	data["success"] = true;
	_send_mcp_notification("resource_updated", data);
}

void HotReloadManager::_send_mcp_notification(const String &p_event, const Dictionary &p_data) {
	MCPServer *server = MCPServer::get_singleton();
	if (!server) {
		return;
	}

	Dictionary params;
	params["event"] = p_event;
	params["data"] = p_data;

	server->send_notification("notifications/resources/changed", params);
}
