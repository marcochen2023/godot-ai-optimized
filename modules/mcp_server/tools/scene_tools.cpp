/**************************************************************************/
/*  scene_tools.cpp                                                       */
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

#include "scene_tools.h"

#include "../scene_json/scene_json_converter.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/object/class_db.h"
#include "core/object/script_language.h"
#include "scene/main/node.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"
#include "scene/resources/packed_scene.h"

// --- MCPGetSceneTreeTool ---

MCPGetSceneTreeTool::MCPGetSceneTreeTool() {
	set_name("get_scene_tree");
	set_description("Returns the current scene tree as a JSON structure with node types, names, paths, and properties.");

	Dictionary props;
	Dictionary max_depth_prop;
	max_depth_prop["type"] = "integer";
	max_depth_prop["description"] = "Maximum depth to traverse (default: -1 for unlimited)";
	props["max_depth"] = max_depth_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

Dictionary MCPGetSceneTreeTool::_node_to_json(Node *p_node, int p_depth, int p_max_depth) {
	Dictionary node_json;
	node_json["name"] = p_node->get_name();
	node_json["type"] = p_node->get_class();
	node_json["path"] = String(p_node->get_path());

	// Include key properties.
	Dictionary properties;
	List<PropertyInfo> prop_list;
	p_node->get_property_list(&prop_list);
	for (const PropertyInfo &pi : prop_list) {
		if (pi.usage & PROPERTY_USAGE_EDITOR) {
			Variant val = p_node->get(pi.name);
			if (val.get_type() != Variant::NIL && val.get_type() != Variant::OBJECT) {
				properties[pi.name] = JSON::from_native(val);
			}
		}
	}
	if (!properties.is_empty()) {
		node_json["properties"] = properties;
	}

	// Script info.
	Ref<Script> script = p_node->get_script();
	if (script.is_valid() && !script->get_path().is_empty()) {
		node_json["script"] = script->get_path();
	}

	// Children.
	if (p_max_depth < 0 || p_depth < p_max_depth) {
		Array children;
		for (int i = 0; i < p_node->get_child_count(); i++) {
			children.push_back(_node_to_json(p_node->get_child(i), p_depth + 1, p_max_depth));
		}
		if (!children.is_empty()) {
			node_json["children"] = children;
		}
	}

	return node_json;
}

Dictionary MCPGetSceneTreeTool::execute(const Dictionary &p_arguments) {
	SceneTree *tree = SceneTree::get_singleton();
	if (!tree) {
		Dictionary result;
		result["error"] = "No SceneTree available";
		return result;
	}

	Node *root = tree->get_current_scene();
	if (!root) {
		root = tree->get_root();
	}

	int max_depth = p_arguments.get("max_depth", -1);
	return _node_to_json(root, 0, max_depth);
}

// --- MCPCreateNodeTool ---

MCPCreateNodeTool::MCPCreateNodeTool() {
	set_name("create_node");
	set_description("Creates a new node and adds it as a child of the specified parent node.");

	Dictionary props;
	Dictionary parent_prop;
	parent_prop["type"] = "string";
	parent_prop["description"] = "NodePath of the parent node";
	props["parent_path"] = parent_prop;

	Dictionary type_prop;
	type_prop["type"] = "string";
	type_prop["description"] = "Type of node to create (e.g. 'Sprite2D', 'CharacterBody3D')";
	props["type"] = type_prop;

	Dictionary name_prop;
	name_prop["type"] = "string";
	name_prop["description"] = "Name for the new node";
	props["name"] = name_prop;

	Dictionary properties_prop;
	properties_prop["type"] = "object";
	properties_prop["description"] = "Properties to set on the new node";
	props["properties"] = properties_prop;

	Array required;
	required.push_back("parent_path");
	required.push_back("type");
	required.push_back("name");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPCreateNodeTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String parent_path = p_arguments.get("parent_path", "");
	String type = p_arguments.get("type", "");
	String name = p_arguments.get("name", "");

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Node *root = tree->get_root();
	Node *parent = root->get_node_or_null(NodePath(parent_path));
	if (!parent) {
		result["error"] = "Parent node not found: " + parent_path;
		return result;
	}

	// Create node of the specified type.
	Object *obj = ClassDB::instantiate(StringName(type));
	if (!obj) {
		result["error"] = "Cannot instantiate type: " + type;
		return result;
	}

	Node *new_node = Object::cast_to<Node>(obj);
	if (!new_node) {
		memdelete(obj);
		result["error"] = "Type is not a Node: " + type;
		return result;
	}

	new_node->set_name(name);

	// Set properties.
	Dictionary properties = p_arguments.get("properties", Dictionary());
	for (const Variant *key = properties.next(nullptr); key; key = properties.next(key)) {
		new_node->set(StringName(*key), properties[*key]);
	}

	parent->add_child(new_node, true);
	new_node->set_owner(tree->get_edited_scene_root() ? tree->get_edited_scene_root() : root);

	result["success"] = true;
	result["path"] = String(new_node->get_path());
	return result;
}

// --- MCPDeleteNodeTool ---

MCPDeleteNodeTool::MCPDeleteNodeTool() {
	set_name("delete_node");
	set_description("Removes a node from the scene tree and frees it.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "NodePath of the node to delete";
	props["node_path"] = path_prop;

	Array required;
	required.push_back("node_path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPDeleteNodeTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String node_path = p_arguments.get("node_path", "");

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Node *node = tree->get_root()->get_node_or_null(NodePath(node_path));
	if (!node) {
		result["error"] = "Node not found: " + node_path;
		return result;
	}

	if (node == tree->get_root()) {
		result["error"] = "Cannot delete root node";
		return result;
	}

	node->queue_free();
	result["success"] = true;
	return result;
}

// --- MCPModifyNodeTool ---

MCPModifyNodeTool::MCPModifyNodeTool() {
	set_name("modify_node");
	set_description("Modifies properties of an existing node in the scene tree.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "NodePath of the node to modify";
	props["node_path"] = path_prop;

	Dictionary properties_prop;
	properties_prop["type"] = "object";
	properties_prop["description"] = "Properties to set (key-value pairs)";
	props["properties"] = properties_prop;

	Array required;
	required.push_back("node_path");
	required.push_back("properties");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPModifyNodeTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String node_path = p_arguments.get("node_path", "");
	Dictionary properties = p_arguments.get("properties", Dictionary());

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Node *node = tree->get_root()->get_node_or_null(NodePath(node_path));
	if (!node) {
		result["error"] = "Node not found: " + node_path;
		return result;
	}

	Array modified;
	for (const Variant *key = properties.next(nullptr); key; key = properties.next(key)) {
		StringName prop_name = StringName(*key);
		Variant value = properties[*key];
		node->set(prop_name, value);
		modified.push_back(String(*key));
	}

	result["success"] = true;
	result["modified_properties"] = modified;
	return result;
}

// --- MCPSaveSceneTool ---

MCPSaveSceneTool::MCPSaveSceneTool() {
	set_name("save_scene");
	set_description("Saves the current scene to a .tscn file at the specified path.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path to save to (e.g. 'res://scenes/main.tscn')";
	props["path"] = path_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPSaveSceneTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	if (path.is_empty()) {
		result["error"] = "Path is required";
		return result;
	}

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Node *scene_root = tree->get_current_scene();
	if (!scene_root) {
		result["error"] = "No current scene";
		return result;
	}

	Ref<PackedScene> packed_scene;
	packed_scene.instantiate();
	Error err = packed_scene->pack(scene_root);
	if (err != OK) {
		result["error"] = "Failed to pack scene: " + itos(err);
		return result;
	}

	err = ResourceSaver::save(packed_scene, path);
	if (err != OK) {
		result["error"] = "Failed to save scene: " + itos(err);
		return result;
	}

	result["success"] = true;
	result["path"] = path;
	return result;
}

// --- MCPLoadSceneTool ---

MCPLoadSceneTool::MCPLoadSceneTool() {
	set_name("load_scene");
	set_description("Loads a scene file and makes it the current scene.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path to load (e.g. 'res://scenes/main.tscn')";
	props["path"] = path_prop;

	Array required;
	required.push_back("path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPLoadSceneTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	if (path.is_empty()) {
		result["error"] = "Path is required";
		return result;
	}

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Error err = tree->change_scene_to_file(path);
	if (err != OK) {
		result["error"] = "Failed to load scene: " + itos(err);
		return result;
	}

	result["success"] = true;
	result["path"] = path;
	return result;
}

// --- MCPBuildSceneTool ---

MCPBuildSceneTool::MCPBuildSceneTool() {
	set_name("build_scene");
	set_description("Builds a complete scene from a JSON description and saves it as a .tscn file. Supports nodes with properties, signal connections, and inline script creation. This is the primary tool for automated scene generation.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path to save the scene (e.g. 'res://scenes/player.tscn')";
	props["path"] = path_prop;

	Dictionary nodes_prop;
	nodes_prop["type"] = "array";
	nodes_prop["description"] = "Array of node definitions. Each: {name, type, parent (relative path), properties:{}}. First node is root.";
	props["nodes"] = nodes_prop;

	Dictionary connections_prop;
	connections_prop["type"] = "array";
	connections_prop["description"] = "Array of signal connections: {source, signal, target, method, flags}";
	props["connections"] = connections_prop;

	Dictionary scripts_prop;
	scripts_prop["type"] = "object";
	scripts_prop["description"] = "Map of script path to content. Scripts are written before scene packing. E.g. {'res://scripts/player.gd': 'extends CharacterBody2D\\n...'}";
	props["scripts"] = scripts_prop;

	Array required;
	required.push_back("path");
	required.push_back("nodes");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPBuildSceneTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String save_path = p_arguments.get("path", "");
	Array nodes = p_arguments.get("nodes", Array());
	Array connections = p_arguments.get("connections", Array());
	Dictionary scripts = p_arguments.get("scripts", Dictionary());

	if (nodes.is_empty()) {
		result["error"] = "At least one node is required";
		return result;
	}

	// Step 1: Write script files to disk.
	Array script_keys = scripts.keys();
	for (int i = 0; i < script_keys.size(); i++) {
		String script_path = script_keys[i];
		String script_content = scripts[script_path];

		String dir_path = script_path.get_base_dir();
		Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_RESOURCES);
		if (da.is_valid() && !da->dir_exists(dir_path)) {
			da->make_dir_recursive(dir_path);
		}

		Ref<FileAccess> fa = FileAccess::open(script_path, FileAccess::WRITE);
		if (fa.is_valid()) {
			fa->store_string(script_content);
			fa->flush();
		}
	}

	// Step 2: Build JSON for SceneJSONConverter.
	Dictionary scene_json;
	scene_json["nodes"] = nodes;
	if (!connections.is_empty()) {
		scene_json["connections"] = connections;
	}

	// Step 3: Convert to PackedScene.
	Ref<PackedScene> packed = SceneJSONConverter::json_to_scene(scene_json);
	if (packed.is_null()) {
		result["error"] = "Failed to build scene from JSON";
		return result;
	}

	// Step 4: Save to disk.
	String dir_path = save_path.get_base_dir();
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_RESOURCES);
	if (da.is_valid() && !da->dir_exists(dir_path)) {
		da->make_dir_recursive(dir_path);
	}

	Error err2 = ResourceSaver::save(packed, save_path);
	if (err2 != OK) {
		result["error"] = "Failed to save scene: " + itos(err2);
		return result;
	}

	result["success"] = true;
	result["path"] = save_path;
	result["node_count"] = nodes.size();
	result["connection_count"] = connections.size();
	result["scripts_written"] = script_keys.size();
	return result;
}

// --- MCPConnectSignalTool ---

MCPConnectSignalTool::MCPConnectSignalTool() {
	set_name("connect_signal");
	set_description("Connects a signal between two nodes in the live scene tree.");

	Dictionary props;
	Dictionary source_prop;
	source_prop["type"] = "string";
	source_prop["description"] = "NodePath of the source node (e.g. '/root/Main/Player')";
	props["source_path"] = source_prop;

	Dictionary signal_prop;
	signal_prop["type"] = "string";
	signal_prop["description"] = "Signal name to connect (e.g. 'body_entered')";
	props["signal_name"] = signal_prop;

	Dictionary target_prop;
	target_prop["type"] = "string";
	target_prop["description"] = "NodePath of the target node";
	props["target_path"] = target_prop;

	Dictionary method_prop;
	method_prop["type"] = "string";
	method_prop["description"] = "Method name on the target to call (e.g. '_on_body_entered')";
	props["method_name"] = method_prop;

	Dictionary flags_prop;
	flags_prop["type"] = "integer";
	flags_prop["description"] = "Connection flags (default: 0)";
	props["flags"] = flags_prop;

	Array required;
	required.push_back("source_path");
	required.push_back("signal_name");
	required.push_back("target_path");
	required.push_back("method_name");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPConnectSignalTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String source_path = p_arguments.get("source_path", "");
	String signal_name = p_arguments.get("signal_name", "");
	String target_path = p_arguments.get("target_path", "");
	String method_name = p_arguments.get("method_name", "");
	int flags = p_arguments.get("flags", 0);

	SceneTree *tree = SceneTree::get_singleton();
	ERR_FAIL_NULL_V(tree, (result["error"] = "No SceneTree", result));

	Node *source = tree->get_root()->get_node_or_null(NodePath(source_path));
	if (!source) {
		result["error"] = "Source node not found: " + source_path;
		return result;
	}

	Node *target = tree->get_root()->get_node_or_null(NodePath(target_path));
	if (!target) {
		result["error"] = "Target node not found: " + target_path;
		return result;
	}

	if (!source->has_signal(signal_name)) {
		result["error"] = "Signal not found on source: " + signal_name;
		return result;
	}

	if (source->is_connected(signal_name, Callable(target, method_name))) {
		result["error"] = "Signal already connected";
		return result;
	}

	Error err3 = source->connect(signal_name, Callable(target, method_name), flags);
	if (err3 != OK) {
		result["error"] = "Failed to connect signal: " + itos(err3);
		return result;
	}

	result["success"] = true;
	result["source"] = source_path;
	result["signal"] = signal_name;
	result["target"] = target_path;
	result["method"] = method_name;
	return result;
}
