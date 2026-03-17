/**************************************************************************/
/*  structured_output.cpp                                                 */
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

#include "structured_output.h"

#include "core/io/json.h"
#include "core/object/class_db.h"
#include "core/os/time.h"

#include <cstdio>

StructuredOutput *StructuredOutput::singleton = nullptr;

StructuredOutput::StructuredOutput() {
	singleton = this;
}

StructuredOutput::~StructuredOutput() {
	if (singleton == this) {
		singleton = nullptr;
	}
}

void StructuredOutput::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_enabled", "enabled"), &StructuredOutput::set_enabled);
	ClassDB::bind_method(D_METHOD("is_enabled"), &StructuredOutput::is_enabled);
	ClassDB::bind_method(D_METHOD("emit_result", "command", "success", "data"), &StructuredOutput::emit_result, DEFVAL(Dictionary()));
	ClassDB::bind_method(D_METHOD("emit_error", "source", "line", "message", "code"), &StructuredOutput::emit_error, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("emit_warning", "source", "line", "message", "code"), &StructuredOutput::emit_warning, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("emit_info", "message", "data"), &StructuredOutput::emit_info, DEFVAL(Dictionary()));
	ClassDB::bind_method(D_METHOD("emit_json_line", "json"), &StructuredOutput::emit_json_line);
}

static String _get_iso_timestamp() {
	if (Time::get_singleton()) {
		return Time::get_singleton()->get_datetime_string_from_system(true) + "Z";
	}
	return "";
}

void StructuredOutput::emit_json_line(const Dictionary &p_json) {
	if (!enabled) {
		return;
	}
	String json_str = JSON::stringify(p_json, "", true, false);
	CharString utf8 = (json_str + "\n").utf8();
	printf("%s", utf8.get_data());
	fflush(stdout);
}

void StructuredOutput::emit_result(const String &p_command, bool p_success, const Dictionary &p_data) {
	Dictionary json;
	json["type"] = "result";
	String ts = _get_iso_timestamp();
	if (!ts.is_empty()) {
		json["timestamp"] = ts;
	}
	json["command"] = p_command;
	json["success"] = p_success;
	if (!p_data.is_empty()) {
		json["data"] = p_data;
	}
	emit_json_line(json);
}

void StructuredOutput::emit_error(const String &p_source, int p_line, const String &p_message, const String &p_code) {
	Dictionary json;
	json["type"] = "error";
	String ts = _get_iso_timestamp();
	if (!ts.is_empty()) {
		json["timestamp"] = ts;
	}
	json["source"] = p_source;
	json["line"] = p_line;
	json["message"] = p_message;
	if (!p_code.is_empty()) {
		json["code"] = p_code;
	}
	emit_json_line(json);
}

void StructuredOutput::emit_warning(const String &p_source, int p_line, const String &p_message, const String &p_code) {
	Dictionary json;
	json["type"] = "warning";
	String ts = _get_iso_timestamp();
	if (!ts.is_empty()) {
		json["timestamp"] = ts;
	}
	json["source"] = p_source;
	json["line"] = p_line;
	json["message"] = p_message;
	if (!p_code.is_empty()) {
		json["code"] = p_code;
	}
	emit_json_line(json);
}

void StructuredOutput::emit_info(const String &p_message, const Dictionary &p_data) {
	Dictionary json;
	json["type"] = "info";
	String ts = _get_iso_timestamp();
	if (!ts.is_empty()) {
		json["timestamp"] = ts;
	}
	json["message"] = p_message;
	if (!p_data.is_empty()) {
		json["data"] = p_data;
	}
	emit_json_line(json);
}
