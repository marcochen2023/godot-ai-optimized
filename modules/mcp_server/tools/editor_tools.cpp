/**************************************************************************/
/*  editor_tools.cpp                                                      */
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

#include "editor_tools.h"

#ifdef TOOLS_ENABLED

#include "core/crypto/crypto_core.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/resource_saver.h"
#include "core/object/class_db.h"
#include "editor/editor_node.h"
#include "editor/editor_data.h"
#include "modules/gdscript/gdscript.h"
#include "scene/main/scene_tree.h"
#include "scene/main/viewport.h"
#include "scene/main/window.h"

// --- MCPGetEditorStateTool ---

MCPGetEditorStateTool::MCPGetEditorStateTool() {
	set_name("get_editor_state");
	set_description("Returns the current editor state including selected nodes and open scenes.");
	set_input_schema(MCPTool::make_object_schema(Dictionary()));
}

Dictionary MCPGetEditorStateTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	EditorNode *editor = EditorNode::get_singleton();
	if (!editor) {
		result["error"] = "Editor not available";
		return result;
	}

	// Selected nodes.
	Array selected;
	EditorSelection *selection = editor->get_editor_selection();
	if (selection) {
		List<Node *> selected_nodes = selection->get_full_selected_node_list();
		for (Node *node : selected_nodes) {
			Dictionary node_info;
			node_info["name"] = node->get_name();
			node_info["type"] = node->get_class();
			node_info["path"] = String(node->get_path());
			selected.push_back(node_info);
		}
	}
	result["selected_nodes"] = selected;

	// Current scene.
	Node *edited_scene = editor->get_edited_scene();
	if (edited_scene) {
		result["current_scene"] = edited_scene->get_scene_file_path();
	} else {
		result["current_scene"] = "";
	}

	return result;
}

// --- MCPTakeScreenshotTool ---

MCPTakeScreenshotTool::MCPTakeScreenshotTool() {
	set_name("take_screenshot");
	set_description("Captures a screenshot of the editor's main viewport and returns it as a base64-encoded PNG.");
	set_input_schema(MCPTool::make_object_schema(Dictionary()));
}

Dictionary MCPTakeScreenshotTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	// Get the main viewport image.
	Viewport *viewport = nullptr;
	Window *main_window = SceneTree::get_singleton() ? SceneTree::get_singleton()->get_root() : nullptr;
	if (main_window) {
		viewport = main_window;
	}

	if (!viewport) {
		result["error"] = "No viewport available";
		return result;
	}

	Ref<Image> image = viewport->get_texture()->get_image();
	if (image.is_null()) {
		result["error"] = "Failed to capture viewport image";
		return result;
	}

	// Encode as PNG and then base64.
	Vector<uint8_t> png_data = image->save_png_to_buffer();
	if (png_data.is_empty()) {
		result["error"] = "Failed to encode PNG";
		return result;
	}

	result["image_base64"] = CryptoCore::b64_encode_str(png_data.ptr(), png_data.size());
	result["width"] = image->get_width();
	result["height"] = image->get_height();
	result["format"] = "png";

	return result;
}

// --- MCPExecuteEditorScriptTool ---

MCPExecuteEditorScriptTool::MCPExecuteEditorScriptTool() {
	set_name("execute_editor_script");
	set_description("Executes arbitrary GDScript code in the editor context. Has access to the scene tree, edited scene root, and editor APIs. Returns the script output and result.");

	Dictionary props;
	Dictionary code_prop;
	code_prop["type"] = "string";
	code_prop["description"] = "GDScript code to execute. Has access to 'scene' (edited scene root) and 'get_tree()'.";
	props["code"] = code_prop;

	Array required;
	required.push_back("code");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPExecuteEditorScriptTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String code = p_arguments.get("code", "");
	if (code.is_empty()) {
		result["error"] = "Code cannot be empty";
		return result;
	}

	// Build a self-contained GDScript that executes the user code.
	String script_source = "@tool\nextends Node\n\nvar result = null\n\nfunc run():\n\tvar scene = get_tree().edited_scene_root\n";

	// Indent user code.
	Vector<String> lines = code.split("\n");
	for (int i = 0; i < lines.size(); i++) {
		script_source += "\t" + lines[i] + "\n";
	}

	Ref<GDScript> script;
	script.instantiate();
	script->set_source_code(script_source);
	Error err = script->reload();

	if (err != OK) {
		result["error"] = "Script parsing error: " + itos(err);
		return result;
	}

	// Create a temporary node, assign the script, add to tree, and run.
	Node *executor = memnew(Node);
	executor->set_name("MCPScriptExecutor");
	executor->set_script(script);

	SceneTree *tree = SceneTree::get_singleton();
	if (!tree) {
		memdelete(executor);
		result["error"] = "No SceneTree available";
		return result;
	}

	tree->get_root()->add_child(executor);
	executor->call("run");

	// Retrieve result.
	Variant script_result = executor->get("result");
	if (script_result.get_type() != Variant::NIL) {
		result["result"] = script_result;
	}

	// Clean up.
	tree->get_root()->remove_child(executor);
	memdelete(executor);

	result["success"] = true;
	return result;
}

// --- MCPCreateResourceTool ---

MCPCreateResourceTool::MCPCreateResourceTool() {
	set_name("create_resource");
	set_description("Creates a new Resource of the specified type and saves it to a .tres file.");

	Dictionary props;
	Dictionary type_prop;
	type_prop["type"] = "string";
	type_prop["description"] = "Resource type to create (e.g. 'StyleBoxFlat', 'Theme', 'Environment')";
	props["resource_type"] = type_prop;

	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path to save the resource (e.g. 'res://resources/my_theme.tres')";
	props["path"] = path_prop;

	Dictionary properties_prop;
	properties_prop["type"] = "object";
	properties_prop["description"] = "Dictionary of property name → value to set on the resource";
	props["properties"] = properties_prop;

	Array required;
	required.push_back("resource_type");
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPCreateResourceTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String resource_type = p_arguments.get("resource_type", "");
	String path = p_arguments.get("path", "");
	Dictionary properties = p_arguments.get("properties", Dictionary());

	if (!ClassDB::class_exists(resource_type)) {
		result["error"] = "Unknown resource type: " + resource_type;
		return result;
	}

	if (!ClassDB::is_parent_class(resource_type, "Resource")) {
		result["error"] = resource_type + " is not a Resource subclass";
		return result;
	}

	Variant instance = ClassDB::instantiate(resource_type);
	Ref<Resource> resource = instance;
	if (resource.is_null()) {
		result["error"] = "Cannot instantiate resource of type: " + resource_type;
		return result;
	}

	// Set properties.
	Array prop_keys = properties.keys();
	for (int i = 0; i < prop_keys.size(); i++) {
		String prop_name = prop_keys[i];
		Variant prop_value = properties[prop_name];
		resource->set(prop_name, prop_value);
	}

	// Ensure directory exists.
	String dir_path = path.get_base_dir();
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_RESOURCES);
	if (da.is_valid() && !da->dir_exists(dir_path)) {
		da->make_dir_recursive(dir_path);
	}

	Error err = ResourceSaver::save(resource, path);
	if (err != OK) {
		result["error"] = "Failed to save resource: " + itos(err);
		return result;
	}

	result["success"] = true;
	result["path"] = path;
	result["resource_type"] = resource_type;
	return result;
}

// --- MCPGetSelectedNodeTool ---

MCPGetSelectedNodeTool::MCPGetSelectedNodeTool() {
	set_name("get_selected_node");
	set_description("Returns detailed information about the currently selected node in the editor, including all its properties.");
	set_input_schema(MCPTool::make_object_schema(Dictionary()));
}

Dictionary MCPGetSelectedNodeTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	EditorNode *editor = EditorNode::get_singleton();
	if (!editor) {
		result["error"] = "Editor not available";
		return result;
	}

	EditorSelection *selection = editor->get_editor_selection();
	if (!selection) {
		result["error"] = "No editor selection available";
		return result;
	}

	List<Node *> selected_nodes = selection->get_full_selected_node_list();
	if (selected_nodes.is_empty()) {
		result["error"] = "No node is currently selected";
		return result;
	}

	Node *node = selected_nodes.front()->get();

	result["name"] = node->get_name();
	result["type"] = node->get_class();
	result["path"] = String(node->get_path());

	// Get all properties.
	Dictionary properties;
	List<PropertyInfo> prop_list;
	node->get_property_list(&prop_list);
	for (const PropertyInfo &pi : prop_list) {
		if (pi.usage & PROPERTY_USAGE_EDITOR) {
			Variant val = node->get(pi.name);
			if (val.get_type() != Variant::OBJECT && val.get_type() != Variant::NIL) {
				properties[pi.name] = val;
			}
		}
	}
	result["properties"] = properties;

	// Get children info.
	Array children;
	for (int i = 0; i < node->get_child_count(); i++) {
		Node *child = node->get_child(i);
		Dictionary child_info;
		child_info["name"] = child->get_name();
		child_info["type"] = child->get_class();
		children.push_back(child_info);
	}
	result["children"] = children;

	// Script info.
	Ref<Script> script = node->get_script();
	if (script.is_valid()) {
		result["script_path"] = script->get_path();
	}

	return result;
}

// --- MCPOpenSceneTool ---

MCPOpenSceneTool::MCPOpenSceneTool() {
	set_name("open_scene");
	set_description("Opens a scene file in the editor.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path of the scene to open (e.g. 'res://scenes/main.tscn')";
	props["path"] = path_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPOpenSceneTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");

	if (!FileAccess::exists(path)) {
		result["error"] = "Scene file not found: " + path;
		return result;
	}

	EditorNode *editor = EditorNode::get_singleton();
	if (!editor) {
		result["error"] = "Editor not available";
		return result;
	}

	editor->load_scene(path);

	result["success"] = true;
	result["path"] = path;
	return result;
}

#endif // TOOLS_ENABLED
