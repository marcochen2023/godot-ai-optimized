/**************************************************************************/
/*  execution_tools.cpp                                                   */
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

#include "execution_tools.h"

#include "scene/main/scene_tree.h"

// --- MCPErrorCapture ---

MCPErrorCapture *MCPErrorCapture::singleton = nullptr;

MCPErrorCapture::MCPErrorCapture() {
	singleton = this;
	error_handler.errfunc = _error_handler;
	error_handler.userdata = this;
}

MCPErrorCapture::~MCPErrorCapture() {
	stop();
	if (singleton == this) {
		singleton = nullptr;
	}
}

void MCPErrorCapture::start() {
	add_error_handler(&error_handler);
}

void MCPErrorCapture::stop() {
	remove_error_handler(&error_handler);
}

void MCPErrorCapture::_error_handler(void *p_user_data, const char *p_function, const char *p_file, int p_line, const char *p_error, const char *p_message, bool p_editor_notify, ErrorHandlerType p_type) {
	MCPErrorCapture *self = static_cast<MCPErrorCapture *>(p_user_data);

	CapturedError err;
	switch (p_type) {
		case ERR_HANDLER_ERROR:
			err.type = "error";
			break;
		case ERR_HANDLER_WARNING:
			err.type = "warning";
			break;
		case ERR_HANDLER_SCRIPT:
			err.type = "script_error";
			break;
		case ERR_HANDLER_SHADER:
			err.type = "shader_error";
			break;
	}
	err.message = (p_message && *p_message) ? String::utf8(p_message) : String::utf8(p_error);
	err.function = String::utf8(p_function);
	err.file = String::utf8(p_file);
	err.line = p_line;

	self->mutex.lock();
	// Keep a max of 1000 errors.
	if (self->errors.size() < 1000) {
		self->errors.push_back(err);
	}
	self->mutex.unlock();
}

Array MCPErrorCapture::get_errors_json() {
	Array result;
	mutex.lock();
	for (const CapturedError &err : errors) {
		Dictionary d;
		d["type"] = err.type;
		d["message"] = err.message;
		d["function"] = err.function;
		d["file"] = err.file;
		d["line"] = err.line;
		result.push_back(d);
	}
	mutex.unlock();
	return result;
}

void MCPErrorCapture::clear() {
	mutex.lock();
	errors.clear();
	mutex.unlock();
}

// --- MCPGetErrorsTool ---

MCPGetErrorsTool::MCPGetErrorsTool() {
	set_name("get_errors");
	set_description("Returns all captured errors and warnings since last clear. Optionally clears after retrieval.");

	Dictionary props;
	Dictionary clear_prop;
	clear_prop["type"] = "boolean";
	clear_prop["description"] = "Clear errors after retrieval (default: true)";
	props["clear"] = clear_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

Dictionary MCPGetErrorsTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	MCPErrorCapture *capture = MCPErrorCapture::get_singleton();
	if (!capture) {
		result["errors"] = Array();
		return result;
	}

	result["errors"] = capture->get_errors_json();

	bool should_clear = p_arguments.get("clear", true);
	if (should_clear) {
		capture->clear();
	}

	return result;
}

// --- MCPRunSceneTool ---

MCPRunSceneTool::MCPRunSceneTool() {
	set_name("run_scene");
	set_description("Loads and runs a specific scene file.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "Path to the scene file (e.g. 'res://scenes/main.tscn')";
	props["path"] = path_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPRunSceneTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Error err = tree->change_scene_to_file(path);
	if (err != OK) {
		result["error"] = "Failed to run scene: " + path;
		return result;
	}

	result["success"] = true;
	result["path"] = path;
	return result;
}

// --- MCPGetDebugOutputTool ---

MCPGetDebugOutputTool::MCPGetDebugOutputTool() {
	set_name("get_debug_output");
	set_description("Returns captured error and debug output since last retrieval.");

	Dictionary props;
	Dictionary limit_prop;
	limit_prop["type"] = "integer";
	limit_prop["description"] = "Maximum number of entries to return (default: 100)";
	props["limit"] = limit_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

Dictionary MCPGetDebugOutputTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	MCPErrorCapture *capture = MCPErrorCapture::get_singleton();
	if (!capture) {
		result["output"] = Array();
		return result;
	}

	Array all_errors = capture->get_errors_json();
	int limit = p_arguments.get("limit", 100);

	if (limit > 0 && all_errors.size() > limit) {
		Array limited;
		for (int i = all_errors.size() - limit; i < all_errors.size(); i++) {
			limited.push_back(all_errors[i]);
		}
		result["output"] = limited;
	} else {
		result["output"] = all_errors;
	}

	result["total"] = all_errors.size();
	return result;
}
