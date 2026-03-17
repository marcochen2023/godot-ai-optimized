/**************************************************************************/
/*  scene_json_converter.cpp                                              */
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

#include "scene_json_converter.h"

#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/object/class_db.h"
#include "scene/main/node.h"

Dictionary SceneJSONConverter::_node_to_json(const Ref<SceneState> &p_state, int p_idx) {
	Dictionary node;

	node["name"] = String(p_state->get_node_name(p_idx));
	node["type"] = String(p_state->get_node_type(p_idx));
	node["path"] = String(p_state->get_node_path(p_idx));
	node["index"] = p_state->get_node_index(p_idx);

	NodePath owner_path = p_state->get_node_owner_path(p_idx);
	if (!owner_path.is_empty()) {
		node["owner"] = String(owner_path);
	}

	// Instance (sub-scene).
	Ref<PackedScene> instance = p_state->get_node_instance(p_idx);
	if (instance.is_valid() && !instance->get_path().is_empty()) {
		node["instance"] = instance->get_path();
	}

	// Groups.
	Vector<StringName> groups = p_state->get_node_groups(p_idx);
	if (!groups.is_empty()) {
		Array group_arr;
		for (const StringName &g : groups) {
			group_arr.push_back(String(g));
		}
		node["groups"] = group_arr;
	}

	// Properties.
	int prop_count = p_state->get_node_property_count(p_idx);
	if (prop_count > 0) {
		Dictionary props;
		for (int i = 0; i < prop_count; i++) {
			String prop_name = String(p_state->get_node_property_name(p_idx, i));
			Variant prop_value = p_state->get_node_property_value(p_idx, i);
			props[prop_name] = JSON::from_native(prop_value);
		}
		node["properties"] = props;
	}

	return node;
}

Dictionary SceneJSONConverter::_connection_to_json(const Ref<SceneState> &p_state, int p_idx) {
	Dictionary conn;

	conn["source"] = String(p_state->get_connection_source(p_idx));
	conn["signal"] = String(p_state->get_connection_signal(p_idx));
	conn["target"] = String(p_state->get_connection_target(p_idx));
	conn["method"] = String(p_state->get_connection_method(p_idx));
	conn["flags"] = p_state->get_connection_flags(p_idx);

	int unbinds = p_state->get_connection_unbinds(p_idx);
	if (unbinds > 0) {
		conn["unbinds"] = unbinds;
	}

	Array binds = p_state->get_connection_binds(p_idx);
	if (!binds.is_empty()) {
		Array json_binds;
		for (int i = 0; i < binds.size(); i++) {
			json_binds.push_back(JSON::from_native(binds[i]));
		}
		conn["binds"] = json_binds;
	}

	return conn;
}

Dictionary SceneJSONConverter::scene_to_json(const Ref<PackedScene> &p_scene) {
	Dictionary output;

	if (p_scene.is_null()) {
		output["error"] = "Null PackedScene";
		return output;
	}

	Ref<SceneState> state = p_scene->get_state();
	if (state.is_null()) {
		output["error"] = "Null SceneState";
		return output;
	}

	output["format"] = "godot_scene_json";
	output["version"] = 1;

	if (!p_scene->get_path().is_empty()) {
		output["source_path"] = p_scene->get_path();
	}

	// Nodes.
	Array nodes;
	int node_count = state->get_node_count();
	for (int i = 0; i < node_count; i++) {
		nodes.push_back(_node_to_json(state, i));
	}
	output["nodes"] = nodes;

	// Connections.
	Array connections;
	int conn_count = state->get_connection_count();
	for (int i = 0; i < conn_count; i++) {
		connections.push_back(_connection_to_json(state, i));
	}
	if (!connections.is_empty()) {
		output["connections"] = connections;
	}

	// Editable instances.
	Vector<NodePath> editable = state->get_editable_instances();
	if (!editable.is_empty()) {
		Array edit_arr;
		for (const NodePath &np : editable) {
			edit_arr.push_back(String(np));
		}
		output["editable_instances"] = edit_arr;
	}

	return output;
}

Ref<PackedScene> SceneJSONConverter::json_to_scene(const Dictionary &p_json) {
	if (!p_json.has("nodes")) {
		return Ref<PackedScene>();
	}

	Array nodes = p_json["nodes"];
	if (nodes.is_empty()) {
		return Ref<PackedScene>();
	}

	// Get the root node info.
	Dictionary root_info = nodes[0];
	String root_type = root_info.get("type", "Node");

	// Instantiate root node.
	Object *root_obj = ClassDB::instantiate(root_type);
	if (!root_obj) {
		return Ref<PackedScene>();
	}

	Node *root_node = Object::cast_to<Node>(root_obj);
	if (!root_node) {
		memdelete(root_obj);
		return Ref<PackedScene>();
	}

	root_node->set_name(root_info.get("name", "Root"));

	// Set root properties.
	if (root_info.has("properties")) {
		Dictionary props = root_info["properties"];
		LocalVector<Variant> keys = props.get_key_list();
		for (const Variant &key : keys) {
			String prop_name = key;
			Variant json_val = props[key];
			Variant native_val = JSON::to_native(json_val);
			root_node->set(prop_name, native_val);
		}
	}

	// Build a map from path to node for parenting.
	HashMap<String, Node *> path_to_node;
	path_to_node["."] = root_node;

	// Create child nodes.
	for (int i = 1; i < nodes.size(); i++) {
		Dictionary node_info = nodes[i];
		String node_type = node_info.get("type", "Node");
		String node_name = node_info.get("name", "Node");
		String node_path_str = node_info.get("path", "");

		// Check if it's an instanced sub-scene.
		if (node_info.has("instance")) {
			String instance_path = node_info["instance"];
			Ref<PackedScene> sub_scene = ResourceLoader::load(instance_path);
			if (sub_scene.is_valid()) {
				Node *inst = sub_scene->instantiate();
				if (inst) {
					inst->set_name(node_name);
					// Set overridden properties.
					if (node_info.has("properties")) {
						Dictionary props = node_info["properties"];
						LocalVector<Variant> keys = props.get_key_list();
						for (const Variant &key : keys) {
							inst->set(key, JSON::to_native(props[key]));
						}
					}

					// Find parent.
					NodePath np(node_path_str);
					String parent_path = ".";
					if (np.get_name_count() > 1) {
						// Parent is everything except the last name.
						Vector<StringName> names;
						for (int n = 0; n < np.get_name_count() - 1; n++) {
							names.push_back(np.get_name(n));
						}
						parent_path = "";
						for (int n = 0; n < names.size(); n++) {
							if (n > 0) {
								parent_path += "/";
							}
							parent_path += String(names[n]);
						}
					}

					Node *parent = path_to_node.has(parent_path) ? path_to_node[parent_path] : root_node;
					parent->add_child(inst);
					inst->set_owner(root_node);

					path_to_node[node_path_str] = inst;
					continue;
				}
			}
		}

		// Normal node creation.
		Object *obj = ClassDB::instantiate(node_type);
		if (!obj) {
			continue;
		}

		Node *node = Object::cast_to<Node>(obj);
		if (!node) {
			memdelete(obj);
			continue;
		}

		node->set_name(node_name);

		// Set properties.
		if (node_info.has("properties")) {
			Dictionary props = node_info["properties"];
			LocalVector<Variant> keys = props.get_key_list();
			for (const Variant &key : keys) {
				node->set(key, JSON::to_native(props[key]));
			}
		}

		// Find parent from path.
		NodePath np(node_path_str);
		String parent_path = ".";
		if (np.get_name_count() > 1) {
			Vector<StringName> names;
			for (int n = 0; n < np.get_name_count() - 1; n++) {
				names.push_back(np.get_name(n));
			}
			parent_path = "";
			for (int n = 0; n < names.size(); n++) {
				if (n > 0) {
					parent_path += "/";
				}
				parent_path += String(names[n]);
			}
		}

		Node *parent = path_to_node.has(parent_path) ? path_to_node[parent_path] : root_node;
		parent->add_child(node);
		node->set_owner(root_node);

		path_to_node[node_path_str] = node;

		// Groups.
		if (node_info.has("groups")) {
			Array groups = node_info["groups"];
			for (int g = 0; g < groups.size(); g++) {
				node->add_to_group(groups[g], true);
			}
		}
	}

	// Connections.
	if (p_json.has("connections")) {
		Array connections = p_json["connections"];
		for (int i = 0; i < connections.size(); i++) {
			Dictionary conn = connections[i];

			String source_path = conn.get("source", ".");
			String signal_name = conn.get("signal", "");
			String target_path = conn.get("target", ".");
			String method_name = conn.get("method", "");
			int flags = conn.get("flags", 0);

			Node *source = root_node->get_node_or_null(NodePath(source_path));
			Node *target = root_node->get_node_or_null(NodePath(target_path));

			if (source && target && !signal_name.is_empty() && !method_name.is_empty()) {
				source->connect(signal_name, Callable(target, method_name), flags);
			}
		}
	}

	// Pack into PackedScene.
	Ref<PackedScene> scene;
	scene.instantiate();
	Error err = scene->pack(root_node);

	// Clean up the temporary tree.
	memdelete(root_node);

	if (err != OK) {
		return Ref<PackedScene>();
	}

	return scene;
}

Error SceneJSONConverter::tscn_file_to_json_file(const String &p_input, const String &p_output) {
	Ref<PackedScene> scene = ResourceLoader::load(p_input, "PackedScene");
	if (scene.is_null()) {
		return ERR_CANT_OPEN;
	}

	Dictionary json = scene_to_json(scene);
	String json_str = JSON::stringify(json, "\t");

	Ref<FileAccess> fa = FileAccess::open(p_output, FileAccess::WRITE);
	if (fa.is_null()) {
		return ERR_CANT_CREATE;
	}

	fa->store_string(json_str);
	return OK;
}

Error SceneJSONConverter::json_file_to_tscn_file(const String &p_input, const String &p_output) {
	Ref<FileAccess> fa = FileAccess::open(p_input, FileAccess::READ);
	if (fa.is_null()) {
		return ERR_CANT_OPEN;
	}

	String json_str = fa->get_as_utf8_string();
	fa.unref();

	Ref<JSON> json;
	json.instantiate();
	Error parse_err = json->parse(json_str);
	if (parse_err != OK) {
		return ERR_PARSE_ERROR;
	}

	Dictionary json_dict = json->get_data();

	Ref<PackedScene> scene = json_to_scene(json_dict);
	if (scene.is_null()) {
		return ERR_INVALID_DATA;
	}

	return ResourceSaver::save(scene, p_output);
}
