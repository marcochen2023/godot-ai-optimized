/**************************************************************************/
/*  execution_tools.h                                                     */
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

#include "../mcp_tool.h"

#include "core/error/error_macros.h"
#include "core/os/mutex.h"
#include "core/templates/ring_buffer.h"

// Captures errors from the engine's error handler chain.
class MCPErrorCapture {
	static MCPErrorCapture *singleton;

	struct CapturedError {
		String type;
		String message;
		String function;
		String file;
		int line = 0;
	};

	Vector<CapturedError> errors;
	Mutex mutex;
	ErrorHandlerList error_handler;

	static void _error_handler(void *p_user_data, const char *p_function, const char *p_file, int p_line, const char *p_error, const char *p_message, bool p_editor_notify, ErrorHandlerType p_type);

public:
	static MCPErrorCapture *get_singleton() { return singleton; }

	void start();
	void stop();
	Array get_errors_json();
	void clear();

	MCPErrorCapture();
	~MCPErrorCapture();
};

// get_errors — Returns captured errors as structured JSON.
class MCPGetErrorsTool : public MCPTool {
public:
	MCPGetErrorsTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// run_scene — Runs a specific scene file.
class MCPRunSceneTool : public MCPTool {
public:
	MCPRunSceneTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// get_debug_output — Returns the captured debug/error output.
class MCPGetDebugOutputTool : public MCPTool {
public:
	MCPGetDebugOutputTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};
