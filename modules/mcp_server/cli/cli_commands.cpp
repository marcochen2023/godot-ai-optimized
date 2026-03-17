/**************************************************************************/
/*  cli_commands.cpp                                                      */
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

#include "cli_commands.h"

#include "gdscript_linter.h"
#include "script_validator.h"

#include "core/config/engine.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/structured_output.h"
#include "core/object/class_db.h"

#ifdef MODULE_GDTEST_ENABLED
#include "modules/gdtest/gdtest_runner.h"
#endif

int CLICommands::validate_scripts(const String &p_path) {
	String path = p_path.is_empty() ? "res://" : p_path;

	Dictionary results = ScriptValidator::validate(path);

	if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
		Dictionary summary = results.get("summary", Dictionary());
		bool success = (int)summary.get("failed", 1) == 0;
		StructuredOutput::get_singleton()->emit_result("validate-scripts", success, results);
	} else {
		print_line(JSON::stringify(results, "\t"));
	}

	Dictionary summary = results.get("summary", Dictionary());
	return (int)summary.get("failed", 1) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

int CLICommands::lint_gdscript(const String &p_path) {
	String path = p_path.is_empty() ? "res://" : p_path;

	Dictionary results = GDScriptLinter::lint(path);

	if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
		Dictionary summary = results.get("summary", Dictionary());
		int total_issues = summary.get("total_issues", 0);
		StructuredOutput::get_singleton()->emit_result("lint-gdscript", total_issues == 0, results);
	} else {
		print_line(JSON::stringify(results, "\t"));
	}

	Dictionary summary = results.get("summary", Dictionary());
	return (int)summary.get("total_issues", 0) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}

int CLICommands::run_gdtests(const String &p_path) {
#ifdef MODULE_GDTEST_ENABLED
	String path = p_path.is_empty() ? "res://tests/" : p_path;

	GDTestRunner runner;
	Error err = runner.run_tests(path);

	if (err == ERR_FILE_NOT_FOUND) {
		Dictionary error_result;
		error_result["error"] = "No test files found at: " + path;
		if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
			StructuredOutput::get_singleton()->emit_result("run-tests", false, error_result);
		} else {
			print_line(JSON::stringify(error_result, "\t"));
		}
		return EXIT_FAILURE;
	}

	Dictionary results = runner.get_results_json();

	if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
		Dictionary summary = results.get("summary", Dictionary());
		bool success = (int)summary.get("failed", 1) == 0;
		StructuredOutput::get_singleton()->emit_result("run-tests", success, results);
	} else {
		print_line(JSON::stringify(results, "\t"));
	}

	Dictionary summary = results.get("summary", Dictionary());
	return (int)summary.get("failed", 1) == 0 ? EXIT_SUCCESS : EXIT_FAILURE;

#else
	print_line("Error: gdtest module not enabled. Build with module_gdtest_enabled=yes.");
	return EXIT_FAILURE;
#endif
}

int CLICommands::dump_api_json(const String &p_output_path) {
	// Use the existing extension API dump infrastructure.
	// For now, delegate to the GDExtension API dump with editor singletons.
	Engine::get_singleton()->set_editor_hint(true);

	Dictionary api;
	api["generator"] = "godot-ai-fork";

	// Collect ClassDB classes.
	Array classes;
	LocalVector<StringName> class_list;
	ClassDB::get_class_list(class_list);
	class_list.sort_custom<StringName::AlphCompare>();

	for (const StringName &class_name : class_list) {
		Dictionary cls;
		cls["name"] = String(class_name);

		StringName parent = ClassDB::get_parent_class(class_name);
		if (parent != StringName()) {
			cls["inherits"] = String(parent);
		}

		// Methods.
		Array methods;
		List<MethodInfo> method_list;
		ClassDB::get_method_list(class_name, &method_list, true);
		for (const MethodInfo &mi : method_list) {
			Dictionary m;
			m["name"] = mi.name;
			m["return_type"] = Variant::get_type_name(mi.return_val.type);

			Array args;
			for (const PropertyInfo &pi : mi.arguments) {
				Dictionary arg;
				arg["name"] = pi.name;
				arg["type"] = Variant::get_type_name(pi.type);
				args.push_back(arg);
			}
			m["arguments"] = args;
			methods.push_back(m);
		}
		cls["methods"] = methods;

		// Properties.
		Array properties;
		List<PropertyInfo> prop_list;
		ClassDB::get_property_list(class_name, &prop_list, true);
		for (const PropertyInfo &pi : prop_list) {
			if (pi.usage & PROPERTY_USAGE_CATEGORY || pi.usage & PROPERTY_USAGE_GROUP || pi.usage & PROPERTY_USAGE_SUBGROUP) {
				continue;
			}
			Dictionary p;
			p["name"] = pi.name;
			p["type"] = Variant::get_type_name(pi.type);
			properties.push_back(p);
		}
		cls["properties"] = properties;

		// Signals.
		Array signals;
		List<MethodInfo> signal_list;
		ClassDB::get_signal_list(class_name, &signal_list, true);
		for (const MethodInfo &si : signal_list) {
			Dictionary s;
			s["name"] = si.name;
			Array sig_args;
			for (const PropertyInfo &pi : si.arguments) {
				Dictionary arg;
				arg["name"] = pi.name;
				arg["type"] = Variant::get_type_name(pi.type);
				sig_args.push_back(arg);
			}
			s["arguments"] = sig_args;
			signals.push_back(s);
		}
		cls["signals"] = signals;

		classes.push_back(cls);
	}

	api["classes"] = classes;

	String json_str = JSON::stringify(api, "\t");

	Ref<FileAccess> fa = FileAccess::open(p_output_path, FileAccess::WRITE);
	if (fa.is_null()) {
		print_line("Error: Cannot write to " + p_output_path);
		return EXIT_FAILURE;
	}

	fa->store_string(json_str);
	fa.unref();

	if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
		Dictionary data;
		data["output_path"] = p_output_path;
		data["class_count"] = classes.size();
		StructuredOutput::get_singleton()->emit_result("dump-api-json", true, data);
	} else {
		print_line("API JSON dumped to: " + p_output_path + " (" + itos(classes.size()) + " classes)");
	}

	return EXIT_SUCCESS;
}
