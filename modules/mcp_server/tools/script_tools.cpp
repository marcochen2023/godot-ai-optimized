/**************************************************************************/
/*  script_tools.cpp                                                      */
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

#include "script_tools.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/resource_loader.h"
#include "core/object/script_language.h"
#include "scene/main/node.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"

// --- MCPCreateScriptTool ---

MCPCreateScriptTool::MCPCreateScriptTool() {
	set_name("create_script");
	set_description("Creates a new script file at the specified path with the given content.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path (e.g. 'res://scripts/player.gd')";
	props["path"] = path_prop;

	Dictionary content_prop;
	content_prop["type"] = "string";
	content_prop["description"] = "Script source code content";
	props["content"] = content_prop;

	Array required;
	required.push_back("path");
	required.push_back("content");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPCreateScriptTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	String content = p_arguments.get("content", "");

	// Ensure directory exists.
	String dir_path = path.get_base_dir();
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_RESOURCES);
	if (da.is_valid() && !da->dir_exists(dir_path)) {
		da->make_dir_recursive(dir_path);
	}

	Ref<FileAccess> fa = FileAccess::open(path, FileAccess::WRITE);
	if (fa.is_null()) {
		result["error"] = "Cannot open file for writing: " + path;
		return result;
	}

	fa->store_string(content);
	fa->flush();

	result["success"] = true;
	result["path"] = path;
	return result;
}

// --- MCPEditScriptTool ---

MCPEditScriptTool::MCPEditScriptTool() {
	set_name("edit_script");
	set_description("Overwrites an existing script file's content.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path of the script to edit";
	props["path"] = path_prop;

	Dictionary content_prop;
	content_prop["type"] = "string";
	content_prop["description"] = "New script source code content";
	props["content"] = content_prop;

	Array required;
	required.push_back("path");
	required.push_back("content");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPEditScriptTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	String content = p_arguments.get("content", "");

	if (!FileAccess::exists(path)) {
		result["error"] = "File not found: " + path;
		return result;
	}

	Ref<FileAccess> fa = FileAccess::open(path, FileAccess::WRITE);
	if (fa.is_null()) {
		result["error"] = "Cannot open file for writing: " + path;
		return result;
	}

	fa->store_string(content);
	fa->flush();

	result["success"] = true;
	result["path"] = path;
	return result;
}

// --- MCPValidateScriptTool ---

MCPValidateScriptTool::MCPValidateScriptTool() {
	set_name("validate_script");
	set_description("Validates a GDScript file for syntax and semantic errors. Returns structured error information.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path of the script to validate (e.g. 'res://scripts/player.gd')";
	props["path"] = path_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPValidateScriptTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");

	if (!FileAccess::exists(path)) {
		result["error"] = "File not found: " + path;
		return result;
	}

	// Read the script content.
	Ref<FileAccess> fa = FileAccess::open(path, FileAccess::READ);
	if (fa.is_null()) {
		result["error"] = "Cannot read file: " + path;
		return result;
	}
	String source = fa->get_as_utf8_string();

	// Use ScriptServer to validate.
	ScriptLanguage *lang = nullptr;
	for (int i = 0; i < ScriptServer::get_language_count(); i++) {
		ScriptLanguage *l = ScriptServer::get_language(i);
		if (l && l->get_name() == "GDScript") {
			lang = l;
			break;
		}
	}

	if (!lang) {
		result["error"] = "GDScript language not available";
		return result;
	}

	// Validate using the language's validator.
	List<String> functions;
	List<ScriptLanguage::ScriptError> script_errors;
	List<ScriptLanguage::Warning> warnings;
	HashSet<int> safe_lines;
	bool valid = lang->validate(source, path, &functions, &script_errors, &warnings, &safe_lines);

	result["valid"] = valid;
	result["path"] = path;

	if (!valid && !script_errors.is_empty()) {
		Array errors;
		for (const ScriptLanguage::ScriptError &se : script_errors) {
			Dictionary err;
			err["message"] = se.message;
			err["line"] = se.line;
			err["column"] = se.column;
			errors.push_back(err);
		}
		result["errors"] = errors;
	} else {
		result["errors"] = Array();
	}

	return result;
}

// --- MCPGetScriptSymbolsTool ---

MCPGetScriptSymbolsTool::MCPGetScriptSymbolsTool() {
	set_name("get_script_symbols");
	set_description("Returns functions, variables, signals, and constants defined in a script file.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path of the script";
	props["path"] = path_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPGetScriptSymbolsTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");

	Ref<Script> script = ResourceLoader::load(path, "Script");
	if (script.is_null()) {
		result["error"] = "Cannot load script: " + path;
		return result;
	}

	// Get method list.
	Array methods;
	List<MethodInfo> method_list;
	script->get_script_method_list(&method_list);
	for (const MethodInfo &mi : method_list) {
		Dictionary method;
		method["name"] = mi.name;
		method["return_type"] = Variant::get_type_name(mi.return_val.type);

		Array args;
		for (const PropertyInfo &arg : mi.arguments) {
			Dictionary a;
			a["name"] = arg.name;
			a["type"] = Variant::get_type_name(arg.type);
			args.push_back(a);
		}
		method["arguments"] = args;
		methods.push_back(method);
	}
	result["methods"] = methods;

	// Get property/variable list.
	Array properties;
	List<PropertyInfo> prop_list;
	script->get_script_property_list(&prop_list);
	for (const PropertyInfo &pi : prop_list) {
		Dictionary prop;
		prop["name"] = pi.name;
		prop["type"] = Variant::get_type_name(pi.type);
		properties.push_back(prop);
	}
	result["properties"] = properties;

	// Get signal list.
	Array signals;
	List<MethodInfo> signal_list;
	script->get_script_signal_list(&signal_list);
	for (const MethodInfo &si : signal_list) {
		Dictionary sig;
		sig["name"] = si.name;
		Array sig_args;
		for (const PropertyInfo &arg : si.arguments) {
			Dictionary a;
			a["name"] = arg.name;
			a["type"] = Variant::get_type_name(arg.type);
			sig_args.push_back(a);
		}
		sig["arguments"] = sig_args;
		signals.push_back(sig);
	}
	result["signals"] = signals;

	result["path"] = path;
	return result;
}

// --- MCPAttachScriptTool ---

MCPAttachScriptTool::MCPAttachScriptTool() {
	set_name("attach_script");
	set_description("Attaches a script to an existing node in the scene tree.");

	Dictionary props;
	Dictionary node_path_prop;
	node_path_prop["type"] = "string";
	node_path_prop["description"] = "NodePath of the target node";
	props["node_path"] = node_path_prop;

	Dictionary script_path_prop;
	script_path_prop["type"] = "string";
	script_path_prop["description"] = "File path of the script to attach";
	props["script_path"] = script_path_prop;

	Array required;
	required.push_back("node_path");
	required.push_back("script_path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPAttachScriptTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String node_path = p_arguments.get("node_path", "");
	String script_path = p_arguments.get("script_path", "");

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Node *node = tree->get_root()->get_node_or_null(NodePath(node_path));
	if (!node) {
		result["error"] = "Node not found: " + node_path;
		return result;
	}

	Ref<Script> script = ResourceLoader::load(script_path, "Script");
	if (script.is_null()) {
		result["error"] = "Cannot load script: " + script_path;
		return result;
	}

	node->set_script(script);

	result["success"] = true;
	result["node_path"] = node_path;
	result["script_path"] = script_path;
	return result;
}

// --- MCPGetScriptMetadataTool ---

MCPGetScriptMetadataTool::MCPGetScriptMetadataTool() {
	set_name("get_script_metadata");
	set_description("Extracts metadata from a GDScript file: class_name, extends, methods, signals, constants, and exports.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path of the script (e.g. 'res://scripts/player.gd')";
	props["path"] = path_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPGetScriptMetadataTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");

	if (!FileAccess::exists(path)) {
		result["error"] = "File not found: " + path;
		return result;
	}

	Ref<FileAccess> fa = FileAccess::open(path, FileAccess::READ);
	if (fa.is_null()) {
		result["error"] = "Cannot read file: " + path;
		return result;
	}
	String source = fa->get_as_utf8_string();

	result["path"] = path;

	// Parse class_name and extends from source.
	String class_name_str;
	String extends_str;
	Array method_names;
	Array signal_names;
	Array constant_names;
	Array export_names;

	Vector<String> lines = source.split("\n");
	for (int i = 0; i < lines.size(); i++) {
		String line = lines[i].strip_edges();

		if (line.begins_with("class_name ")) {
			class_name_str = line.substr(11).strip_edges();
		} else if (line.begins_with("extends ")) {
			extends_str = line.substr(8).strip_edges();
		} else if (line.begins_with("func ")) {
			String func_name = line.substr(5);
			int paren = func_name.find("(");
			if (paren >= 0) {
				func_name = func_name.substr(0, paren).strip_edges();
			}
			method_names.push_back(func_name);
		} else if (line.begins_with("signal ")) {
			String sig_name = line.substr(7);
			int paren = sig_name.find("(");
			if (paren >= 0) {
				sig_name = sig_name.substr(0, paren).strip_edges();
			}
			signal_names.push_back(sig_name);
		} else if (line.begins_with("const ")) {
			String const_name = line.substr(6);
			int eq = const_name.find("=");
			if (eq >= 0) {
				const_name = const_name.substr(0, eq).strip_edges();
			}
			// Remove type annotation if present.
			int colon = const_name.find(":");
			if (colon >= 0) {
				const_name = const_name.substr(0, colon).strip_edges();
			}
			constant_names.push_back(const_name);
		} else if (line.begins_with("@export")) {
			// Next non-empty line should be the var declaration.
			for (int j = i + 1; j < lines.size(); j++) {
				String next_line = lines[j].strip_edges();
				if (next_line.is_empty()) {
					continue;
				}
				if (next_line.begins_with("var ")) {
					String var_name = next_line.substr(4);
					int colon = var_name.find(":");
					int eq = var_name.find("=");
					int end = var_name.length();
					if (colon >= 0 && (colon < end)) {
						end = colon;
					}
					if (eq >= 0 && (eq < end)) {
						end = eq;
					}
					export_names.push_back(var_name.substr(0, end).strip_edges());
				}
				break;
			}
		}
	}

	result["class_name"] = class_name_str;
	result["extends"] = extends_str;
	result["methods"] = method_names;
	result["signals"] = signal_names;
	result["constants"] = constant_names;
	result["exports"] = export_names;
	result["line_count"] = lines.size();

	return result;
}

// --- MCPCreateScriptTemplateTool ---

MCPCreateScriptTemplateTool::MCPCreateScriptTemplateTool() {
	set_name("create_script_template");
	set_description("Generates a GDScript file from a template with configurable sections (extends, class_name, variables, functions, signals, ready, process).");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path to create (e.g. 'res://scripts/enemy.gd')";
	props["path"] = path_prop;

	Dictionary extends_prop;
	extends_prop["type"] = "string";
	extends_prop["description"] = "Base class to extend (default: 'Node')";
	props["base_class"] = extends_prop;

	Dictionary class_name_prop;
	class_name_prop["type"] = "string";
	class_name_prop["description"] = "Optional class_name for the script";
	props["class_name"] = class_name_prop;

	Dictionary include_ready_prop;
	include_ready_prop["type"] = "boolean";
	include_ready_prop["description"] = "Include _ready() function (default: true)";
	props["include_ready"] = include_ready_prop;

	Dictionary include_process_prop;
	include_process_prop["type"] = "boolean";
	include_process_prop["description"] = "Include _process(delta) function (default: false)";
	props["include_process"] = include_process_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPCreateScriptTemplateTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	String base_class = p_arguments.get("base_class", "Node");
	String cls_name = p_arguments.get("class_name", "");
	bool include_ready = p_arguments.get("include_ready", true);
	bool include_process = p_arguments.get("include_process", false);

	String content;

	if (!cls_name.is_empty()) {
		content += "class_name " + cls_name + "\n";
	}
	content += "extends " + base_class + "\n\n";

	if (include_ready) {
		content += "\nfunc _ready() -> void:\n\tpass\n";
	}

	if (include_process) {
		content += "\nfunc _process(delta: float) -> void:\n\tpass\n";
	}

	// Ensure directory exists.
	String dir_path = path.get_base_dir();
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_RESOURCES);
	if (da.is_valid() && !da->dir_exists(dir_path)) {
		da->make_dir_recursive(dir_path);
	}

	Ref<FileAccess> fa = FileAccess::open(path, FileAccess::WRITE);
	if (fa.is_null()) {
		result["error"] = "Cannot open file for writing: " + path;
		return result;
	}

	fa->store_string(content);
	fa->flush();

	result["success"] = true;
	result["path"] = path;
	result["content"] = content;
	return result;
}
