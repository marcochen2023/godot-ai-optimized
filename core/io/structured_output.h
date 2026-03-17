/**************************************************************************/
/*  structured_output.h                                                   */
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

#include "core/object/object.h"
#include "core/variant/dictionary.h"
#include "core/variant/variant.h"

// Singleton for emitting structured JSON Lines output from CLI commands.
// Used by --validate-scripts, --lint-gdscript, --run-tests, etc.
// Outputs one JSON object per line to stdout for machine consumption.
class StructuredOutput : public Object {
	GDCLASS(StructuredOutput, Object);

	static StructuredOutput *singleton;
	bool enabled = false;

protected:
	static void _bind_methods();

public:
	static StructuredOutput *get_singleton() { return singleton; }

	void set_enabled(bool p_enabled) { enabled = p_enabled; }
	bool is_enabled() const { return enabled; }

	// Emit a result from a CLI command.
	void emit_result(const String &p_command, bool p_success, const Dictionary &p_data = Dictionary());

	// Emit a structured error.
	void emit_error(const String &p_source, int p_line, const String &p_message, const String &p_code = "");

	// Emit a structured warning.
	void emit_warning(const String &p_source, int p_line, const String &p_message, const String &p_code = "");

	// Emit a structured info message.
	void emit_info(const String &p_message, const Dictionary &p_data = Dictionary());

	// Emit raw JSON line (for custom output).
	void emit_json_line(const Dictionary &p_json);

	StructuredOutput();
	~StructuredOutput();
};
