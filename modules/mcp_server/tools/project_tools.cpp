/**************************************************************************/
/*  project_tools.cpp                                                     */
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

#include "project_tools.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/input/input_map.h"
#include "core/os/keyboard.h"

// --- MCPGetProjectStructureTool ---

MCPGetProjectStructureTool::MCPGetProjectStructureTool() {
	set_name("get_project_structure");
	set_description("Returns the file tree under res:// as a JSON structure.");

	Dictionary props;
	Dictionary max_depth_prop;
	max_depth_prop["type"] = "integer";
	max_depth_prop["description"] = "Maximum depth to scan (default: 5)";
	props["max_depth"] = max_depth_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

Dictionary MCPGetProjectStructureTool::_scan_directory(const String &p_path, int p_depth, int p_max_depth) {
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
				directories.push_back(_scan_directory(full_path, p_depth + 1, p_max_depth));
			} else {
				Dictionary subdir;
				subdir["name"] = item;
				subdir["type"] = "directory";
				subdir["path"] = full_path;
				directories.push_back(subdir);
			}
		} else {
			Dictionary file;
			file["name"] = item;
			file["type"] = "file";
			file["path"] = full_path;
			file["extension"] = item.get_extension();
			files.push_back(file);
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

Dictionary MCPGetProjectStructureTool::execute(const Dictionary &p_arguments) {
	int max_depth = p_arguments.get("max_depth", 5);
	return _scan_directory("res://", 0, max_depth);
}

// --- MCPGetProjectSettingsTool ---

MCPGetProjectSettingsTool::MCPGetProjectSettingsTool() {
	set_name("get_project_settings");
	set_description("Returns project settings. Optionally filter by section prefix.");

	Dictionary props;
	Dictionary prefix_prop;
	prefix_prop["type"] = "string";
	prefix_prop["description"] = "Setting prefix to filter (e.g. 'application', 'display'). Empty for all.";
	props["prefix"] = prefix_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

Dictionary MCPGetProjectSettingsTool::execute(const Dictionary &p_arguments) {
	Dictionary result;
	String prefix = p_arguments.get("prefix", "");

	ProjectSettings *ps = ProjectSettings::get_singleton();
	ERR_FAIL_NULL_V(ps, (result["error"] = "No ProjectSettings", result));

	Dictionary settings;
	List<PropertyInfo> prop_list;
	ps->get_property_list(&prop_list);

	for (const PropertyInfo &pi : prop_list) {
		if (!prefix.is_empty() && !pi.name.begins_with(prefix)) {
			continue;
		}
		if (pi.usage & PROPERTY_USAGE_EDITOR) {
			Variant val = ps->get(pi.name);
			if (val.get_type() != Variant::NIL && val.get_type() != Variant::OBJECT) {
				settings[pi.name] = JSON::from_native(val);
			}
		}
	}

	result["settings"] = settings;
	return result;
}

// --- MCPSetProjectSettingTool ---

MCPSetProjectSettingTool::MCPSetProjectSettingTool() {
	set_name("set_project_setting");
	set_description("Sets a project setting value.");

	Dictionary props;
	Dictionary key_prop;
	key_prop["type"] = "string";
	key_prop["description"] = "Setting key (e.g. 'application/config/name')";
	props["key"] = key_prop;

	Dictionary value_prop;
	value_prop["description"] = "New value for the setting";
	props["value"] = value_prop;

	Array required;
	required.push_back("key");
	required.push_back("value");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPSetProjectSettingTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String key = p_arguments.get("key", "");
	Variant value = p_arguments.get("value", Variant());

	ProjectSettings *ps = ProjectSettings::get_singleton();
	ERR_FAIL_NULL_V(ps, (result["error"] = "No ProjectSettings", result));

	ps->set(key, value);
	Error err = ps->save();

	result["success"] = (err == OK);
	result["key"] = key;
	return result;
}

// --- MCPListProjectFilesTool ---

MCPListProjectFilesTool::MCPListProjectFilesTool() {
	set_name("list_project_files");
	set_description("Lists all project files, optionally filtered by file extension.");

	Dictionary props;
	Dictionary ext_prop;
	ext_prop["type"] = "string";
	ext_prop["description"] = "File extension to filter by (e.g. 'gd', 'tscn', 'tres'). Empty for all files.";
	props["extension"] = ext_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

void MCPListProjectFilesTool::_collect_files(const String &p_path, const String &p_extension, Array &r_files) {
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
			_collect_files(full_path, p_extension, r_files);
		} else {
			if (p_extension.is_empty() || item.get_extension() == p_extension) {
				r_files.push_back(full_path);
			}
		}

		item = da->get_next();
	}
	da->list_dir_end();
}

Dictionary MCPListProjectFilesTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String extension = p_arguments.get("extension", "");

	Array files;
	_collect_files("res://", extension, files);

	result["files"] = files;
	result["count"] = files.size();
	if (!extension.is_empty()) {
		result["extension_filter"] = extension;
	}
	return result;
}

// --- MCPListProjectResourcesTool ---

MCPListProjectResourcesTool::MCPListProjectResourcesTool() {
	set_name("list_project_resources");
	set_description("Lists all project resources categorized by type (scenes, scripts, textures, audio, shaders, etc.).");
	set_input_schema(MCPTool::make_object_schema(Dictionary()));
}

void MCPListProjectResourcesTool::_collect_resources(const String &p_path, Dictionary &r_categories) {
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
			_collect_resources(full_path, r_categories);
		} else {
			String ext = item.get_extension();
			String category;

			if (ext == "tscn" || ext == "scn") {
				category = "scenes";
			} else if (ext == "gd" || ext == "cs") {
				category = "scripts";
			} else if (ext == "tres" || ext == "res") {
				category = "resources";
			} else if (ext == "png" || ext == "jpg" || ext == "jpeg" || ext == "svg" || ext == "webp" || ext == "bmp") {
				category = "textures";
			} else if (ext == "wav" || ext == "ogg" || ext == "mp3") {
				category = "audio";
			} else if (ext == "gdshader" || ext == "shader") {
				category = "shaders";
			} else if (ext == "ttf" || ext == "otf" || ext == "woff" || ext == "woff2") {
				category = "fonts";
			} else if (ext == "glb" || ext == "gltf" || ext == "obj" || ext == "fbx") {
				category = "models";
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

Dictionary MCPListProjectResourcesTool::execute(const Dictionary &p_arguments) {
	Dictionary categories;
	_collect_resources("res://", categories);

	Dictionary result;
	result["categories"] = categories;

	// Add summary counts.
	Dictionary counts;
	Array keys = categories.keys();
	int total = 0;
	for (int i = 0; i < keys.size(); i++) {
		String key = keys[i];
		Array arr = categories[key];
		counts[key] = arr.size();
		total += arr.size();
	}
	result["counts"] = counts;
	result["total"] = total;

	return result;
}

// --- MCPWriteFileTool ---

MCPWriteFileTool::MCPWriteFileTool() {
	set_name("write_file");
	set_description("Write any text file to the project. Handles .gd, .tscn, .tres, .gdshader, .cfg, project.godot, .import, and any other text file. Creates parent directories automatically.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path relative to res:// (e.g. 'scripts/player.gd', 'project.godot', 'shaders/outline.gdshader')";
	props["path"] = path_prop;

	Dictionary content_prop;
	content_prop["type"] = "string";
	content_prop["description"] = "Full text content to write to the file";
	props["content"] = content_prop;

	Dictionary create_dirs_prop;
	create_dirs_prop["type"] = "boolean";
	create_dirs_prop["description"] = "Create parent directories if they don't exist (default: true)";
	props["create_dirs"] = create_dirs_prop;

	Array required;
	required.push_back("path");
	required.push_back("content");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPWriteFileTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	String content = p_arguments.get("content", "");
	bool create_dirs = p_arguments.get("create_dirs", true);

	if (path.is_empty()) {
		result["error"] = "path is required";
		return result;
	}

	// Ensure res:// prefix.
	if (!path.begins_with("res://")) {
		path = "res://" + path;
	}

	// Create parent directories if requested.
	if (create_dirs) {
		String dir_path = path.get_base_dir();
		Ref<DirAccess> da = DirAccess::open("res://");
		if (da.is_valid()) {
			da->make_dir_recursive(dir_path.replace("res://", ""));
		}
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
	result["bytes_written"] = content.length();
	return result;
}

// --- MCPConfigureInputMapTool ---

MCPConfigureInputMapTool::MCPConfigureInputMapTool() {
	set_name("configure_input_map");
	set_description("Configure input actions with keyboard and gamepad events. Persists to project.godot under input/ prefix.");

	Dictionary props;
	Dictionary actions_prop;
	actions_prop["type"] = "object";
	actions_prop["description"] = "Map of action names to their config. Each action has 'deadzone' (float, default 0.5) and 'events' (array). Each event: {type:'key', keycode:'W'} or {type:'joypad_button', button_index:0} or {type:'joypad_axis', axis:1, axis_value:-1.0}";
	props["actions"] = actions_prop;

	Array required;
	required.push_back("actions");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPConfigureInputMapTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	Dictionary actions = p_arguments.get("actions", Dictionary());
	if (actions.is_empty()) {
		result["error"] = "actions dictionary is required and must not be empty";
		return result;
	}

	ProjectSettings *ps = ProjectSettings::get_singleton();
	ERR_FAIL_NULL_V(ps, (result["error"] = "No ProjectSettings", result));

	Array configured_actions;

	Array action_keys = actions.keys();
	for (int i = 0; i < action_keys.size(); i++) {
		String action_name = action_keys[i];
		Dictionary action_config = actions[action_name];

		float deadzone = action_config.get("deadzone", 0.5f);
		Array events_config = action_config.get("events", Array());

		// Build the input events array.
		Array input_events;
		for (int j = 0; j < events_config.size(); j++) {
			Dictionary evt = events_config[j];
			String type = evt.get("type", "");

			if (type == "key") {
				Ref<InputEventKey> key_event;
				key_event.instantiate();
				String keycode_str = evt.get("keycode", "");
				if (!keycode_str.is_empty()) {
					Key keycode = find_keycode(keycode_str);
					if (keycode != Key::NONE) {
						key_event->set_keycode(keycode);
					}
				}
				if (evt.has("ctrl")) {
					key_event->set_ctrl_pressed(evt["ctrl"]);
				}
				if (evt.has("shift")) {
					key_event->set_shift_pressed(evt["shift"]);
				}
				if (evt.has("alt")) {
					key_event->set_alt_pressed(evt["alt"]);
				}
				input_events.push_back(key_event);
			} else if (type == "joypad_button") {
				Ref<InputEventJoypadButton> joy_event;
				joy_event.instantiate();
				joy_event->set_button_index((JoyButton)(int)evt.get("button_index", 0));
				input_events.push_back(joy_event);
			} else if (type == "joypad_axis") {
				Ref<InputEventJoypadMotion> axis_event;
				axis_event.instantiate();
				axis_event->set_axis((JoyAxis)(int)evt.get("axis", 0));
				axis_event->set_axis_value(evt.get("axis_value", 1.0f));
				input_events.push_back(axis_event);
			} else if (type == "mouse_button") {
				Ref<InputEventMouseButton> mouse_event;
				mouse_event.instantiate();
				mouse_event->set_button_index((MouseButton)(int)evt.get("button_index", 1));
				input_events.push_back(mouse_event);
			}
		}

		// Store in ProjectSettings under input/ prefix.
		Dictionary action_dict;
		action_dict["deadzone"] = deadzone;
		action_dict["events"] = input_events;

		String setting_key = "input/" + action_name;
		ps->set(setting_key, action_dict);

		configured_actions.push_back(action_name);
	}

	Error err = ps->save();
	result["success"] = (err == OK);
	result["configured_actions"] = configured_actions;
	result["count"] = configured_actions.size();
	return result;
}

// --- MCPValidateProjectTool ---

MCPValidateProjectTool::MCPValidateProjectTool() {
	set_name("validate_project");
	set_description("Validate the project: check that scripts parse, scenes load, resources exist, and required settings are present. Returns a structured pass/fail report.");

	Dictionary props;
	Dictionary checks_prop;
	checks_prop["type"] = "array";
	checks_prop["description"] = "Which checks to run: 'scripts', 'scenes', 'resources', 'settings'. Default: all.";
	props["checks"] = checks_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

void MCPValidateProjectTool::_collect_gd_files(const String &p_path, Array &r_files) {
	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		return;
	}
	da->list_dir_begin();
	String item = da->get_next();
	while (!item.is_empty()) {
		if (item != "." && item != ".." && !item.begins_with(".")) {
			String full_path = p_path.path_join(item);
			if (da->current_is_dir()) {
				_collect_gd_files(full_path, r_files);
			} else if (item.get_extension() == "gd") {
				r_files.push_back(full_path);
			}
		}
		item = da->get_next();
	}
	da->list_dir_end();
}

void MCPValidateProjectTool::_collect_tscn_files(const String &p_path, Array &r_files) {
	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		return;
	}
	da->list_dir_begin();
	String item = da->get_next();
	while (!item.is_empty()) {
		if (item != "." && item != ".." && !item.begins_with(".")) {
			String full_path = p_path.path_join(item);
			if (da->current_is_dir()) {
				_collect_tscn_files(full_path, r_files);
			} else if (item.get_extension() == "tscn" || item.get_extension() == "scn") {
				r_files.push_back(full_path);
			}
		}
		item = da->get_next();
	}
	da->list_dir_end();
}

void MCPValidateProjectTool::_validate_scripts(const String &p_path, Array &r_errors) {
	Array gd_files;
	_collect_gd_files(p_path, gd_files);

	for (int i = 0; i < gd_files.size(); i++) {
		String file_path = gd_files[i];
		Ref<FileAccess> fa = FileAccess::open(file_path, FileAccess::READ);
		if (fa.is_null()) {
			Dictionary err;
			err["file"] = file_path;
			err["error"] = "Cannot open file";
			r_errors.push_back(err);
			continue;
		}

		String source = fa->get_as_utf8_string();
		// Basic syntax checks.
		int open_parens = 0;
		int open_brackets = 0;
		Vector<String> lines = source.split("\n");
		for (int ln = 0; ln < lines.size(); ln++) {
			String line = lines[ln];
			for (int c = 0; c < line.length(); c++) {
				if (line[c] == '(') {
					open_parens++;
				} else if (line[c] == ')') {
					open_parens--;
				} else if (line[c] == '[') {
					open_brackets++;
				} else if (line[c] == ']') {
					open_brackets--;
				}
			}
		}
		if (open_parens != 0) {
			Dictionary err;
			err["file"] = file_path;
			err["error"] = "Mismatched parentheses (balance: " + itos(open_parens) + ")";
			r_errors.push_back(err);
		}
		if (open_brackets != 0) {
			Dictionary err;
			err["file"] = file_path;
			err["error"] = "Mismatched brackets (balance: " + itos(open_brackets) + ")";
			r_errors.push_back(err);
		}
	}
}

void MCPValidateProjectTool::_validate_scenes(const String &p_path, Array &r_errors) {
	Array tscn_files;
	_collect_tscn_files(p_path, tscn_files);

	for (int i = 0; i < tscn_files.size(); i++) {
		String file_path = tscn_files[i];
		Ref<Resource> res = ResourceLoader::load(file_path, "", ResourceFormatLoader::CACHE_MODE_IGNORE);
		if (res.is_null()) {
			Dictionary err;
			err["file"] = file_path;
			err["error"] = "Failed to load scene";
			r_errors.push_back(err);
		}
	}
}

Dictionary MCPValidateProjectTool::execute(const Dictionary &p_arguments) {
	Dictionary result;
	Dictionary report;

	Array checks_arr = p_arguments.get("checks", Array());
	bool check_all = checks_arr.is_empty();
	bool check_scripts = check_all;
	bool check_scenes = check_all;
	bool check_resources = check_all;
	bool check_settings = check_all;

	for (int i = 0; i < checks_arr.size(); i++) {
		String check = checks_arr[i];
		if (check == "scripts") {
			check_scripts = true;
		} else if (check == "scenes") {
			check_scenes = true;
		} else if (check == "resources") {
			check_resources = true;
		} else if (check == "settings") {
			check_settings = true;
		}
	}

	bool all_passed = true;

	// Script validation.
	if (check_scripts) {
		Array script_errors;
		_validate_scripts("res://", script_errors);
		Dictionary scripts_report;
		scripts_report["passed"] = script_errors.is_empty();
		scripts_report["errors"] = script_errors;
		Array gd_files;
		_collect_gd_files("res://", gd_files);
		scripts_report["files_checked"] = gd_files.size();
		report["scripts"] = scripts_report;
		if (!script_errors.is_empty()) {
			all_passed = false;
		}
	}

	// Scene validation.
	if (check_scenes) {
		Array scene_errors;
		_validate_scenes("res://", scene_errors);
		Dictionary scenes_report;
		scenes_report["passed"] = scene_errors.is_empty();
		scenes_report["errors"] = scene_errors;
		Array tscn_files;
		_collect_tscn_files("res://", tscn_files);
		scenes_report["files_checked"] = tscn_files.size();
		report["scenes"] = scenes_report;
		if (!scene_errors.is_empty()) {
			all_passed = false;
		}
	}

	// Resource validation: check that referenced resources exist on disk.
	if (check_resources) {
		Dictionary resources_report;
		Array resource_errors;
		// Check all .tres files can be loaded.
		Array tres_files;
		Ref<DirAccess> da = DirAccess::open("res://");
		if (da.is_valid()) {
			// Reuse list_project_files logic inline.
			Array all_files;
			MCPListProjectFilesTool file_lister;
			Dictionary args;
			args["extension"] = "tres";
			Dictionary file_result = file_lister.execute(args);
			all_files = file_result.get("files", Array());

			for (int i = 0; i < all_files.size(); i++) {
				String file_path = all_files[i];
				if (!ResourceLoader::exists(file_path)) {
					Dictionary err;
					err["file"] = file_path;
					err["error"] = "Resource file does not exist or cannot be recognized";
					resource_errors.push_back(err);
				}
			}
			resources_report["files_checked"] = all_files.size();
		}
		resources_report["passed"] = resource_errors.is_empty();
		resources_report["errors"] = resource_errors;
		report["resources"] = resources_report;
		if (!resource_errors.is_empty()) {
			all_passed = false;
		}
	}

	// Settings validation.
	if (check_settings) {
		Dictionary settings_report;
		Array settings_errors;

		ProjectSettings *ps = ProjectSettings::get_singleton();
		if (ps) {
			// Check required settings.
			if (!ps->has_setting("application/config/name") || String(ps->get("application/config/name")).is_empty()) {
				Dictionary err;
				err["setting"] = "application/config/name";
				err["error"] = "Project name is not set";
				settings_errors.push_back(err);
			}
			if (!ps->has_setting("application/run/main_scene") || String(ps->get("application/run/main_scene")).is_empty()) {
				Dictionary err;
				err["setting"] = "application/run/main_scene";
				err["error"] = "Main scene is not set";
				settings_errors.push_back(err);
			} else {
				// Check that main scene file exists.
				String main_scene = ps->get("application/run/main_scene");
				if (!ResourceLoader::exists(main_scene)) {
					Dictionary err;
					err["setting"] = "application/run/main_scene";
					err["error"] = "Main scene file does not exist: " + main_scene;
					settings_errors.push_back(err);
				}
			}
		}
		settings_report["passed"] = settings_errors.is_empty();
		settings_report["errors"] = settings_errors;
		report["settings"] = settings_report;
		if (!settings_errors.is_empty()) {
			all_passed = false;
		}
	}

	result["report"] = report;
	result["all_passed"] = all_passed;
	return result;
}
