/**************************************************************************/
/*  mcp_prompt.h                                                         */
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

// Base class for MCP prompts — reusable prompt templates for AI clients.
// Each prompt has a name, description, arguments schema, and generates messages.
class MCPPrompt : public RefCounted {
	GDCLASS(MCPPrompt, RefCounted);

	String name;
	String description;
	Array arguments; // Array of Dictionary: {name, description, required}

protected:
	static void _bind_methods() {}

public:
	void set_name(const String &p_name) { name = p_name; }
	String get_name() const { return name; }

	void set_description(const String &p_description) { description = p_description; }
	String get_description() const { return description; }

	void set_arguments(const Array &p_arguments) { arguments = p_arguments; }
	Array get_arguments() const { return arguments; }

	// Generate prompt messages given the supplied arguments.
	virtual Dictionary get_prompt(const Dictionary &p_arguments) { return Dictionary(); }

	// Build a prompt description for prompts/list.
	Dictionary to_description() const {
		Dictionary desc;
		desc["name"] = name;
		desc["description"] = description;
		if (!arguments.is_empty()) {
			desc["arguments"] = arguments;
		}
		return desc;
	}

	MCPPrompt() {}
	virtual ~MCPPrompt() {}
};
