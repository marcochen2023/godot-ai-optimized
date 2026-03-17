/**************************************************************************/
/*  script_validator.cpp                                                  */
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

#include "script_validator.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/object/script_language.h"

void ScriptValidator::_discover_scripts(const String &p_path, Vector<String> &r_files) {
	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		// Might be a single file.
		if (p_path.ends_with(".gd")) {
			r_files.push_back(p_path);
		}
		return;
	}

	da->list_dir_begin();
	String item = da->get_next();
	while (!item.is_empty()) {
		if (item == "." || item == "..") {
			item = da->get_next();
			continue;
		}

		String full_path = p_path.path_join(item);

		if (da->current_is_dir()) {
			// Skip hidden directories and .godot cache.
			if (!item.begins_with(".")) {
				_discover_scripts(full_path, r_files);
			}
		} else if (item.ends_with(".gd")) {
			r_files.push_back(full_path);
		}

		item = da->get_next();
	}
	da->list_dir_end();
}

Dictionary ScriptValidator::validate_file(const String &p_path) {
	Dictionary result;
	result["path"] = p_path;

	Ref<FileAccess> fa = FileAccess::open(p_path, FileAccess::READ);
	if (fa.is_null()) {
		result["status"] = "error";
		result["message"] = "Cannot open file: " + p_path;
		return result;
	}

	String source = fa->get_as_utf8_string();
	fa.unref();

	// Find GDScript language.
	ScriptLanguage *gdscript = nullptr;
	for (int i = 0; i < ScriptServer::get_language_count(); i++) {
		if (ScriptServer::get_language(i)->get_name() == "GDScript") {
			gdscript = ScriptServer::get_language(i);
			break;
		}
	}

	if (!gdscript) {
		result["status"] = "error";
		result["message"] = "GDScript language not available";
		return result;
	}

	List<ScriptLanguage::ScriptError> errors;
	List<ScriptLanguage::Warning> warnings;
	List<String> functions;

	bool valid = gdscript->validate(source, p_path, &functions, &errors, &warnings);

	result["valid"] = valid;

	if (valid) {
		result["status"] = "passed";
	} else {
		result["status"] = "failed";
	}

	// Errors.
	Array error_arr;
	for (const ScriptLanguage::ScriptError &err : errors) {
		Dictionary e;
		e["line"] = err.line;
		e["column"] = err.column;
		e["message"] = err.message;
		error_arr.push_back(e);
	}
	if (!error_arr.is_empty()) {
		result["errors"] = error_arr;
	}

	// Warnings.
	Array warn_arr;
	for (const ScriptLanguage::Warning &w : warnings) {
		Dictionary wd;
		wd["line"] = w.start_line;
		wd["message"] = w.message;
		wd["code"] = w.string_code;
		warn_arr.push_back(wd);
	}
	if (!warn_arr.is_empty()) {
		result["warnings"] = warn_arr;
	}

	// Functions.
	Array func_arr;
	for (const String &f : functions) {
		func_arr.push_back(f);
	}
	if (!func_arr.is_empty()) {
		result["functions"] = func_arr;
	}

	return result;
}

Dictionary ScriptValidator::validate(const String &p_path) {
	Vector<String> scripts;
	_discover_scripts(p_path, scripts);

	int total = 0;
	int passed = 0;
	int failed = 0;

	Array files;

	for (const String &script_path : scripts) {
		Dictionary file_result = validate_file(script_path);
		files.push_back(file_result);
		total++;

		String status = file_result.get("status", "error");
		if (status == "passed") {
			passed++;
		} else {
			failed++;
		}
	}

	Dictionary output;
	output["files"] = files;

	Dictionary summary;
	summary["total"] = total;
	summary["passed"] = passed;
	summary["failed"] = failed;
	output["summary"] = summary;

	return output;
}
