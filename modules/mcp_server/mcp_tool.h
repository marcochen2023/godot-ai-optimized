/**************************************************************************/
/*  mcp_tool.h                                                            */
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

#include "core/object/ref_counted.h"
#include "core/variant/dictionary.h"

// Base class for MCP tools that can be called by AI clients.
// Each tool has a name, description, JSON Schema for input, and an execute method.
class MCPTool : public RefCounted {
	GDCLASS(MCPTool, RefCounted);

	String name;
	String description;
	Dictionary input_schema;

protected:
	static void _bind_methods();

public:
	void set_name(const String &p_name) { name = p_name; }
	String get_name() const { return name; }

	void set_description(const String &p_description) { description = p_description; }
	String get_description() const { return description; }

	void set_input_schema(const Dictionary &p_schema) { input_schema = p_schema; }
	Dictionary get_input_schema() const { return input_schema; }

	// Execute the tool with the given arguments. Returns a Dictionary with the result.
	// Must be overridden by concrete tool implementations.
	virtual Dictionary execute(const Dictionary &p_arguments);

	// Build the JSON Schema with common helper.
	static Dictionary make_object_schema(const Dictionary &p_properties, const Array &p_required = Array());

	MCPTool() {}
	virtual ~MCPTool() {}
};
