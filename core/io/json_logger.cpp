/**************************************************************************/
/*  json_logger.cpp                                                       */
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

#include "json_logger.h"

#include "core/os/time.h"

#include <cstdio>

#if defined(MINGW_ENABLED) || defined(_MSC_VER)
#define sprintf sprintf_s
#endif

String JSONLogger::_get_timestamp() {
	// Use OS time for ISO 8601 timestamp.
	if (Time::get_singleton()) {
		return Time::get_singleton()->get_datetime_string_from_system(true) + "Z";
	}
	return "";
}

String JSONLogger::_escape_json_string(const String &p_str) {
	String result;
	for (int i = 0; i < p_str.length(); i++) {
		char32_t c = p_str[i];
		switch (c) {
			case '\"':
				result += "\\\"";
				break;
			case '\\':
				result += "\\\\";
				break;
			case '\b':
				result += "\\b";
				break;
			case '\f':
				result += "\\f";
				break;
			case '\n':
				result += "\\n";
				break;
			case '\r':
				result += "\\r";
				break;
			case '\t':
				result += "\\t";
				break;
			default:
				if (c < 0x20) {
					char buf[8];
					snprintf(buf, sizeof(buf), "\\u%04x", (unsigned int)c);
					result += buf;
				} else {
					result += c;
				}
				break;
		}
	}
	return result;
}

void JSONLogger::logv(const char *p_format, va_list p_list, bool p_err) {
	if (!should_log(p_err)) {
		return;
	}

	const int static_buf_size = 512;
	char static_buf[static_buf_size];
	char *buf = static_buf;
	va_list list_copy;
	va_copy(list_copy, p_list);
	int len = vsnprintf(buf, static_buf_size, p_format, p_list);
	if (len >= static_buf_size) {
		buf = (char *)Memory::alloc_static(len + 1);
		vsnprintf(buf, len + 1, p_format, list_copy);
	}
	va_end(list_copy);

	String message = String::utf8(buf);
	if (len >= static_buf_size) {
		Memory::free_static(buf);
	}

	// Strip trailing newlines for cleaner JSON.
	while (message.ends_with("\n")) {
		message = message.substr(0, message.length() - 1);
	}

	if (message.is_empty()) {
		return;
	}

	String type = p_err ? "error" : "info";
	String timestamp = _get_timestamp();

	String json_line = "{\"type\":\"" + type + "\"";
	if (!timestamp.is_empty()) {
		json_line += ",\"timestamp\":\"" + timestamp + "\"";
	}
	json_line += ",\"message\":\"" + _escape_json_string(message) + "\"";
	json_line += "}\n";

	CharString utf8 = json_line.utf8();
	if (p_err) {
		fprintf(stderr, "%s", utf8.get_data());
	} else {
		printf("%s", utf8.get_data());
		if (_flush_stdout_on_print) {
			fflush(stdout);
		}
	}
}

void JSONLogger::log_error(const char *p_function, const char *p_file, int p_line, const char *p_code, const char *p_rationale, bool p_editor_notify, ErrorType p_type, const Vector<Ref<ScriptBacktrace>> &p_script_backtraces) {
	if (!should_log(true)) {
		return;
	}

	String type;
	switch (p_type) {
		case ERR_ERROR:
			type = "error";
			break;
		case ERR_WARNING:
			type = "warning";
			break;
		case ERR_SCRIPT:
			type = "script_error";
			break;
		case ERR_SHADER:
			type = "shader_error";
			break;
	}

	String message = (p_rationale && *p_rationale) ? String::utf8(p_rationale) : String::utf8(p_code);
	String timestamp = _get_timestamp();
	String function = String::utf8(p_function);
	String file = String::utf8(p_file);

	String json_line = "{\"type\":\"" + type + "\"";
	if (!timestamp.is_empty()) {
		json_line += ",\"timestamp\":\"" + timestamp + "\"";
	}
	json_line += ",\"message\":\"" + _escape_json_string(message) + "\"";
	json_line += ",\"function\":\"" + _escape_json_string(function) + "\"";
	json_line += ",\"file\":\"" + _escape_json_string(file) + "\"";
	json_line += ",\"line\":" + itos(p_line);
	if (p_code && *p_code) {
		json_line += ",\"code\":\"" + _escape_json_string(String::utf8(p_code)) + "\"";
	}
	json_line += "}\n";

	CharString utf8 = json_line.utf8();
	fprintf(stderr, "%s", utf8.get_data());
}
