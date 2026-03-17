/**************************************************************************/
/*  resource_providers.cpp                                                */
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

#include "resource_providers.h"

#include "../mcp_server.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/object/class_db.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_node.h"
#include "editor/editor_data.h"
#include "editor/scene/editor_scene_tabs.h"
#include "editor/script/script_editor_base.h"
#include "editor/script/script_editor_plugin.h"
#endif

// Helper: collect files with a given extension recursively.
static void _collect_files_with_ext(const String &p_path, const String &p_ext, Array &r_files) {
	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		return;
	}

	da->list_dir_begin();
	String item = da->get_next();
	while (!item.is_empty()) {
		if (item == "." || item == ".." || item.begins_with(".")) {
			item = da->get_next();
			continue;
		}

		String full_path = p_path.path_join(item);
		if (da->current_is_dir()) {
			_collect_files_with_ext(full_path, p_ext, r_files);
		} else if (item.get_extension() == p_ext) {
			r_files.push_back(full_path);
		}

		item = da->get_next();
	}
	da->list_dir_end();
}

// --- MCPScenesResource ---

MCPScenesResource::MCPScenesResource() {
	set_uri("godot://scenes");
	set_name("godot/scenes");
	set_description("List of all scene files (.tscn, .scn) in the project.");
}

Dictionary MCPScenesResource::read() {
	Dictionary result;
	Array scenes;
	_collect_files_with_ext("res://", "tscn", scenes);
	_collect_files_with_ext("res://", "scn", scenes);
	result["scenes"] = scenes;
	result["count"] = scenes.size();
	return result;
}

// --- MCPScriptsResource ---

MCPScriptsResource::MCPScriptsResource() {
	set_uri("godot://scripts");
	set_name("godot/scripts");
	set_description("List of all GDScript files (.gd) in the project.");
}

Dictionary MCPScriptsResource::read() {
	Dictionary result;
	Array scripts;
	_collect_files_with_ext("res://", "gd", scripts);
	result["scripts"] = scripts;
	result["count"] = scripts.size();
	return result;
}

// --- MCPProjectStructureResource ---

MCPProjectStructureResource::MCPProjectStructureResource() {
	set_uri("godot://project/structure");
	set_name("godot/project/structure");
	set_description("Full directory tree of the project.");
}

Dictionary MCPProjectStructureResource::_scan_dir(const String &p_path, int p_depth, int p_max_depth) {
	Dictionary dir_json;
	dir_json["name"] = p_path.get_file().is_empty() ? p_path : p_path.get_file();
	dir_json["type"] = "directory";
	dir_json["path"] = p_path;

	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		return dir_json;
	}

	Array files;
	Array directories;

	da->list_dir_begin();
	String item = da->get_next();
	while (!item.is_empty()) {
		if (item == "." || item == ".." || item.begins_with(".")) {
			item = da->get_next();
			continue;
		}

		String full_path = p_path.path_join(item);
		if (da->current_is_dir()) {
			if (p_depth < p_max_depth) {
				directories.push_back(_scan_dir(full_path, p_depth + 1, p_max_depth));
			}
		} else {
			files.push_back(item);
		}

		item = da->get_next();
	}
	da->list_dir_end();

	if (!directories.is_empty()) {
		dir_json["directories"] = directories;
	}
	if (!files.is_empty()) {
		dir_json["files"] = files;
	}

	return dir_json;
}

Dictionary MCPProjectStructureResource::read() {
	return _scan_dir("res://", 0, 5);
}

// --- MCPProjectSettingsResource ---

MCPProjectSettingsResource::MCPProjectSettingsResource() {
	set_uri("godot://project/settings");
	set_name("godot/project/settings");
	set_description("Key project settings (application name, window size, rendering, etc.).");
}

Dictionary MCPProjectSettingsResource::read() {
	Dictionary result;

	ProjectSettings *ps = ProjectSettings::get_singleton();
	if (!ps) {
		result["error"] = "ProjectSettings not available";
		return result;
	}

	Dictionary settings;

	// Key settings that are most useful.
	const char *important_keys[] = {
		"application/config/name",
		"application/config/description",
		"application/run/main_scene",
		"display/window/size/viewport_width",
		"display/window/size/viewport_height",
		"rendering/renderer/rendering_method",
		"input_devices/pointing/emulate_touch_from_mouse",
		nullptr
	};

	for (int i = 0; important_keys[i]; i++) {
		String key = important_keys[i];
		if (ps->has_setting(key)) {
			Variant val = ps->get(key);
			if (val.get_type() != Variant::OBJECT && val.get_type() != Variant::NIL) {
				settings[key] = val;
			}
		}
	}

	result["settings"] = settings;
	return result;
}

// --- MCPProjectResourcesResource ---

MCPProjectResourcesResource::MCPProjectResourcesResource() {
	set_uri("godot://project/resources");
	set_name("godot/project/resources");
	set_description("Categorized list of all project resources (scenes, scripts, textures, audio, etc.).");
}

void MCPProjectResourcesResource::_collect(const String &p_path, Dictionary &r_categories) {
	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		return;
	}

	da->list_dir_begin();
	String item = da->get_next();
	while (!item.is_empty()) {
		if (item == "." || item == ".." || item.begins_with(".")) {
			item = da->get_next();
			continue;
		}

		String full_path = p_path.path_join(item);
		if (da->current_is_dir()) {
			_collect(full_path, r_categories);
		} else {
			String ext = item.get_extension();
			String category;

			if (ext == "tscn" || ext == "scn") {
				category = "scenes";
			} else if (ext == "gd" || ext == "cs") {
				category = "scripts";
			} else if (ext == "tres" || ext == "res") {
				category = "resources";
			} else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "svg" || ext == "webp") {
				category = "textures";
			} else if (ext == "wav" || ext == "ogg" || ext == "mp3") {
				category = "audio";
			} else if (ext == "gdshader" || ext == "shader") {
				category = "shaders";
			} else if (ext == "ttf" || ext == "otf") {
				category = "fonts";
			} else {
				category = "other";
			}

			if (!r_categories.has(category)) {
				r_categories[category] = Array();
			}
			Array arr = r_categories[category];
			arr.push_back(full_path);
			r_categories[category] = arr;
		}

		item = da->get_next();
	}
	da->list_dir_end();
}

Dictionary MCPProjectResourcesResource::read() {
	Dictionary categories;
	_collect("res://", categories);

	Dictionary result;
	result["categories"] = categories;
	return result;
}

// --- MCPClassesResource ---

MCPClassesResource::MCPClassesResource() {
	set_uri("godot://classes");
	set_name("godot/classes");
	set_description("Hierarchical listing of all Godot classes organized by category (Node2D, Node3D, Control, Resource).");
}

Dictionary MCPClassesResource::read() {
	Dictionary result;

	// Categories: group classes by their root parent.
	struct CategoryDef {
		const char *name;
		const char *parent;
	};
	CategoryDef categories[] = {
		{ "node_2d", "Node2D" },
		{ "node_3d", "Node3D" },
		{ "control", "Control" },
		{ "resource", "Resource" },
		{ "node_other", "Node" },
	};

	LocalVector<StringName> all_classes;
	ClassDB::get_class_list(all_classes);

	Dictionary categorized;
	Array uncategorized;

	for (int c = 0; c < 5; c++) {
		categorized[categories[c].name] = Array();
	}

	for (const StringName &cls : all_classes) {
		if (!ClassDB::can_instantiate(cls)) {
			continue;
		}

		bool found = false;
		// Check specific categories first (Node2D, Node3D, Control before generic Node).
		for (int c = 0; c < 4; c++) {
			if (ClassDB::is_parent_class(cls, categories[c].parent) || String(cls) == categories[c].parent) {
				Array arr = categorized[categories[c].name];
				arr.push_back(String(cls));
				categorized[categories[c].name] = arr;
				found = true;
				break;
			}
		}
		if (!found) {
			// Check if it's a Node at all.
			if (ClassDB::is_parent_class(cls, "Node")) {
				Array arr = categorized["node_other"];
				arr.push_back(String(cls));
				categorized["node_other"] = arr;
			}
			// Non-node, non-resource classes are skipped for brevity.
		}
	}

	// Sort each category.
	Array keys = categorized.keys();
	for (int i = 0; i < keys.size(); i++) {
		Array arr = categorized[keys[i]];
		arr.sort();
		categorized[keys[i]] = arr;
	}

	result["categories"] = categorized;
	return result;
}

// --- MCPNodeTypesResource ---

MCPNodeTypesResource::MCPNodeTypesResource() {
	set_uri("godot://api/node_types");
	set_name("godot/api/node_types");
	set_description("Quick-reference of common Godot node types with key properties and typical use cases.");
}

Dictionary MCPNodeTypesResource::read() {
	Dictionary result;
	Array types;

	auto add_type = [&](const char *p_type, const char *p_use, const char *p_key_props) {
		Dictionary t;
		t["type"] = p_type;
		t["use_case"] = p_use;
		t["key_properties"] = p_key_props;
		t["can_instantiate"] = ClassDB::can_instantiate(p_type);
		types.push_back(t);
	};

	// 2D nodes.
	add_type("Node2D", "Base for all 2D game objects", "position, rotation, scale, z_index");
	add_type("Sprite2D", "Display a 2D texture", "texture, offset, flip_h, flip_v, region_enabled");
	add_type("AnimatedSprite2D", "Sprite with animation frames", "sprite_frames, animation, playing, speed_scale");
	add_type("CharacterBody2D", "Player/NPC with move_and_slide", "velocity, motion_mode, up_direction, floor_max_angle");
	add_type("RigidBody2D", "Physics-driven body", "mass, gravity_scale, linear_velocity, angular_velocity");
	add_type("StaticBody2D", "Immovable collision body", "physics_material_override, constant_linear_velocity");
	add_type("Area2D", "Detect overlaps, apply effects", "gravity, gravity_direction, monitoring, monitorable");
	add_type("CollisionShape2D", "Collision shape for physics bodies", "shape, disabled, one_way_collision");
	add_type("TileMapLayer", "Tile-based 2D maps", "tile_set, cell_quadrant_size");
	add_type("Camera2D", "2D game camera", "zoom, offset, position_smoothing_enabled, drag_horizontal_enabled");
	add_type("Timer", "Countdown timer (fires timeout signal)", "wait_time, one_shot, autostart");
	add_type("AudioStreamPlayer", "Play audio (non-positional)", "stream, volume_db, pitch_scale, autoplay");
	add_type("AudioStreamPlayer2D", "Positional 2D audio", "stream, volume_db, max_distance, attenuation");
	add_type("ParticleProcessMaterial", "GPU particle material", "emission_shape, direction, spread, gravity, initial_velocity");
	add_type("GPUParticles2D", "GPU-accelerated 2D particles", "amount, process_material, texture, emitting, lifetime");
	add_type("CanvasLayer", "Separate canvas rendering layer", "layer, offset, transform");
	add_type("RayCast2D", "Raycasting for collision detection", "target_position, collision_mask, collide_with_areas");
	add_type("Path2D", "2D path for PathFollow2D", "curve");
	add_type("PathFollow2D", "Follow a Path2D curve", "progress, progress_ratio, rotates, loop");
	add_type("NavigationAgent2D", "AI pathfinding agent", "target_position, path_desired_distance, navigation_layers");
	add_type("Line2D", "Draw 2D lines", "points, width, default_color, texture");

	// 3D nodes.
	add_type("Node3D", "Base for all 3D game objects", "position, rotation, scale, visible");
	add_type("MeshInstance3D", "Display a 3D mesh", "mesh, material_override, skeleton");
	add_type("CharacterBody3D", "3D player/NPC with physics", "velocity, motion_mode, up_direction, floor_max_angle");
	add_type("RigidBody3D", "Physics-driven 3D body", "mass, gravity_scale, linear_velocity, angular_velocity");
	add_type("Camera3D", "3D game camera", "fov, near, far, current, projection");
	add_type("DirectionalLight3D", "Sun-like directional light", "light_color, light_energy, shadow_enabled");
	add_type("WorldEnvironment", "Global 3D environment settings", "environment");

	// Control nodes.
	add_type("Control", "Base UI element", "anchor_*, offset_*, size, position, mouse_filter");
	add_type("Label", "Display text", "text, horizontal_alignment, autowrap_mode, label_settings");
	add_type("Button", "Clickable button", "text, icon, disabled, toggle_mode");
	add_type("TextureRect", "Display texture in UI", "texture, stretch_mode, expand_mode");
	add_type("TextEdit", "Multi-line text editor", "text, placeholder_text, editable, wrap_mode");
	add_type("LineEdit", "Single-line text input", "text, placeholder_text, max_length, secret");
	add_type("ProgressBar", "Progress indicator", "value, min_value, max_value, show_percentage");
	add_type("HBoxContainer", "Horizontal layout container", "alignment, separation");
	add_type("VBoxContainer", "Vertical layout container", "alignment, separation");
	add_type("MarginContainer", "Adds margins around child", "margin_*");
	add_type("PanelContainer", "Container with panel background", "theme_override_styles/panel");
	add_type("ColorRect", "Solid color rectangle", "color");

	result["types"] = types;
	result["count"] = types.size();
	return result;
}

// --- MCPPropertyHintsResource ---

MCPPropertyHintsResource::MCPPropertyHintsResource() {
	set_uri("godot://api/property_hints");
	set_name("godot/api/property_hints");
	set_description("Type mapping reference for Godot property types: how to set Vector2, Color, NodePath, Resource, etc. from JSON/MCP.");
}

Dictionary MCPPropertyHintsResource::read() {
	Dictionary result;
	Array mappings;

	auto add_mapping = [&](const char *p_type, const char *p_json_format, const char *p_example) {
		Dictionary m;
		m["godot_type"] = p_type;
		m["json_format"] = p_json_format;
		m["example"] = p_example;
		mappings.push_back(m);
	};

	add_mapping("Vector2", "{\"x\": float, \"y\": float}", "{\"x\": 100.0, \"y\": 200.0}");
	add_mapping("Vector2i", "{\"x\": int, \"y\": int}", "{\"x\": 10, \"y\": 20}");
	add_mapping("Vector3", "{\"x\": float, \"y\": float, \"z\": float}", "{\"x\": 1.0, \"y\": 2.0, \"z\": 3.0}");
	add_mapping("Rect2", "{\"x\": float, \"y\": float, \"w\": float, \"h\": float}", "{\"x\": 0, \"y\": 0, \"w\": 64, \"h\": 64}");
	add_mapping("Color", "{\"r\": float, \"g\": float, \"b\": float, \"a\": float} (0-1 range) or \"#RRGGBB\"", "{\"r\": 1.0, \"g\": 0.0, \"b\": 0.0, \"a\": 1.0}");
	add_mapping("NodePath", "string", "\"../Player\"");
	add_mapping("Resource", "\"res://path/to/resource.tres\"", "\"res://sprites/player.png\"");
	add_mapping("bool", "true/false", "true");
	add_mapping("int", "integer", "42");
	add_mapping("float", "number", "3.14");
	add_mapping("String", "string", "\"Hello World\"");
	add_mapping("StringName", "string (auto-converted)", "\"animation_name\"");
	add_mapping("Array", "JSON array", "[1, 2, 3]");
	add_mapping("Dictionary", "JSON object", "{\"key\": \"value\"}");
	add_mapping("PackedVector2Array", "array of {x,y} objects", "[{\"x\":0,\"y\":0}, {\"x\":1,\"y\":1}]");
	add_mapping("Transform2D", "{\"origin\": {x,y}, \"x\": {x,y}, \"y\": {x,y}}", "{\"origin\":{\"x\":0,\"y\":0}}");
	add_mapping("Enum", "integer value or string name", "0 or \"MODE_KINEMATIC\"");

	result["type_mappings"] = mappings;
	result["note"] = "When setting properties via modify_node or build_scene, use these JSON formats. Resource paths use res:// prefix. NodePaths are relative to the node being configured.";
	return result;
}

#ifdef TOOLS_ENABLED

// --- MCPEditorStateResource ---

MCPEditorStateResource::MCPEditorStateResource() {
	set_uri("godot://editor/state");
	set_name("godot/editor/state");
	set_description("Current editor state including selected nodes and open scenes.");
}

Dictionary MCPEditorStateResource::read() {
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
			Dictionary info;
			info["name"] = node->get_name();
			info["type"] = node->get_class();
			info["path"] = String(node->get_path());
			selected.push_back(info);
		}
	}
	result["selected_nodes"] = selected;

	// Current scene.
	Node *edited_scene = editor->get_edited_scene();
	if (edited_scene) {
		result["current_scene"] = edited_scene->get_scene_file_path();
		result["current_scene_root"] = edited_scene->get_name();
	}

	return result;
}

// --- MCPCurrentSceneResource ---

MCPCurrentSceneResource::MCPCurrentSceneResource() {
	set_uri("godot://scene/current");
	set_name("godot/scene/current");
	set_description("Information about the currently edited scene including its node tree.");
}

Dictionary MCPCurrentSceneResource::read() {
	Dictionary result;

	EditorNode *editor = EditorNode::get_singleton();
	if (!editor) {
		result["error"] = "Editor not available";
		return result;
	}

	Node *scene_root = editor->get_edited_scene();
	if (!scene_root) {
		result["error"] = "No scene currently edited";
		return result;
	}

	result["scene_path"] = scene_root->get_scene_file_path();
	result["root_name"] = scene_root->get_name();
	result["root_type"] = scene_root->get_class();

	// Build simple node tree.
	Array nodes;
	List<Node *> stack;
	stack.push_back(scene_root);
	while (!stack.is_empty()) {
		Node *node = stack.front()->get();
		stack.pop_front();

		Dictionary info;
		info["name"] = node->get_name();
		info["type"] = node->get_class();
		info["path"] = String(scene_root->get_path_to(node));
		nodes.push_back(info);

		for (int i = 0; i < node->get_child_count(); i++) {
			stack.push_back(node->get_child(i));
		}
	}
	result["nodes"] = nodes;
	result["node_count"] = nodes.size();

	return result;
}

// --- MCPSelectedNodeResource ---

MCPSelectedNodeResource::MCPSelectedNodeResource() {
	set_uri("godot://editor/selected_node");
	set_name("godot/editor/selected_node");
	set_description("Detailed information about the currently selected node in the editor.");
}

Dictionary MCPSelectedNodeResource::read() {
	Dictionary result;

	EditorNode *editor = EditorNode::get_singleton();
	if (!editor) {
		result["error"] = "Editor not available";
		return result;
	}

	EditorSelection *selection = editor->get_editor_selection();
	if (!selection) {
		result["error"] = "No selection available";
		return result;
	}

	List<Node *> selected = selection->get_full_selected_node_list();
	if (selected.is_empty()) {
		result["error"] = "No node selected";
		return result;
	}

	Node *node = selected.front()->get();
	result["name"] = node->get_name();
	result["type"] = node->get_class();
	result["path"] = String(node->get_path());

	// Key properties.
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

	// Script info.
	Ref<Script> script = node->get_script();
	if (script.is_valid()) {
		result["script_path"] = script->get_path();
	}

	return result;
}

// --- MCPCurrentScriptResource ---

MCPCurrentScriptResource::MCPCurrentScriptResource() {
	set_uri("godot://editor/current_script");
	set_name("godot/editor/current_script");
	set_description("Information about the currently open script in the script editor.");
}

Dictionary MCPCurrentScriptResource::read() {
	Dictionary result;

	EditorNode *editor = EditorNode::get_singleton();
	if (!editor) {
		result["error"] = "Editor not available";
		return result;
	}

	// Try to get the currently edited script via the script editor.
	ScriptEditor *script_editor = ScriptEditor::get_singleton();
	if (!script_editor) {
		result["error"] = "Script editor not available";
		return result;
	}

	ScriptEditorBase *current_editor = script_editor->get_current_editor();
	Ref<Script> current_script = current_editor ? Object::cast_to<Script>(current_editor->get_edited_resource().ptr()) : nullptr;
	if (current_script.is_null()) {
		result["error"] = "No script currently open";
		return result;
	}

	result["path"] = current_script->get_path();
	result["class"] = current_script->get_class();

	// Read the source code.
	String path = current_script->get_path();
	if (FileAccess::exists(path)) {
		Ref<FileAccess> fa = FileAccess::open(path, FileAccess::READ);
		if (fa.is_valid()) {
			result["source"] = fa->get_as_utf8_string();
		}
	}

	return result;
}

#endif // TOOLS_ENABLED

// --- Registration ---

void register_all_mcp_resources(MCPServer *p_server) {
	{
		Ref<MCPScenesResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPScriptsResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPProjectStructureResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPProjectSettingsResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPProjectResourcesResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPClassesResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPNodeTypesResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPPropertyHintsResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
}

void register_editor_mcp_resources(MCPServer *p_server) {
#ifdef TOOLS_ENABLED
	{
		Ref<MCPEditorStateResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPCurrentSceneResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPSelectedNodeResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
	{
		Ref<MCPCurrentScriptResource> res;
		res.instantiate();
		p_server->register_resource(res);
	}
#endif
}
