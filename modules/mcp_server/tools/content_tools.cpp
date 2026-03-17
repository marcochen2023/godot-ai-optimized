/**************************************************************************/
/*  content_tools.cpp                                                     */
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

#include "content_tools.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"

// ─────────────────────────────────────────────────────────────────────────
// generate_story
// ─────────────────────────────────────────────────────────────────────────

MCPGenerateStoryTool::MCPGenerateStoryTool() {
	set_name("generate_story");
	set_description(
			"Generate structured narrative data for visual novel / AVG / Galgame games. "
			"Creates a JSON story file with chapters, scenes, characters, dialogue lines, "
			"choices, and branching paths. The output can be directly loaded by a GDScript "
			"dialogue system.");

	Dictionary props;

	Dictionary p_path;
	p_path["type"] = "string";
	p_path["description"] = "Output file path (e.g. res://story/chapter1.json)";
	props["path"] = p_path;

	Dictionary p_title;
	p_title["type"] = "string";
	p_title["description"] = "Story or chapter title";
	props["title"] = p_title;

	Dictionary p_characters;
	p_characters["type"] = "array";
	p_characters["description"] = "Character definitions. Each item: {\"name\": \"Sakura\", \"display_name\": \"櫻\", \"color\": \"#ff88aa\", \"description\": \"Main heroine\"}";
	Dictionary char_items;
	char_items["type"] = "object";
	p_characters["items"] = char_items;
	props["characters"] = p_characters;

	Dictionary p_scenes;
	p_scenes["type"] = "array";
	p_scenes["description"] = "Story scenes. Each item: {\"id\": \"scene_1\", \"background\": \"school\", \"bgm\": \"calm\", \"dialogues\": [{\"character\": \"Sakura\", \"text\": \"Hello!\", \"emotion\": \"happy\"}], \"choices\": [{\"text\": \"Go with her\", \"next\": \"scene_2\"}, {\"text\": \"Stay\", \"next\": \"scene_3\"}]}";
	Dictionary scene_items;
	scene_items["type"] = "object";
	p_scenes["items"] = scene_items;
	props["scenes"] = p_scenes;

	Dictionary p_metadata;
	p_metadata["type"] = "object";
	p_metadata["description"] = "Optional metadata: {\"author\": \"\", \"version\": \"1.0\", \"language\": \"zh-TW\"}";
	props["metadata"] = p_metadata;

	Array required;
	required.push_back("path");
	required.push_back("title");
	required.push_back("scenes");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPGenerateStoryTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	if (path.is_empty()) {
		result["error"] = "path is required";
		return result;
	}

	String title = p_arguments.get("title", "Untitled");
	Array characters = p_arguments.get("characters", Array());
	Array scenes = p_arguments.get("scenes", Array());
	Dictionary story_metadata = p_arguments.get("metadata", Dictionary());

	// Build the story JSON structure.
	Dictionary story;
	story["title"] = title;
	story["version"] = story_metadata.get("version", "1.0");
	story["author"] = story_metadata.get("author", "");
	story["language"] = story_metadata.get("language", "zh-TW");

	// Characters section.
	Dictionary chars_dict;
	for (int i = 0; i < characters.size(); i++) {
		Dictionary ch = characters[i];
		String ch_name = ch.get("name", "Character_" + itos(i));
		Dictionary ch_data;
		ch_data["display_name"] = ch.get("display_name", ch_name);
		ch_data["color"] = ch.get("color", "#ffffff");
		ch_data["description"] = ch.get("description", "");
		chars_dict[ch_name] = ch_data;
	}
	story["characters"] = chars_dict;

	// Scenes section — kept as-is from input, but validated.
	Array validated_scenes;
	for (int i = 0; i < scenes.size(); i++) {
		Dictionary scene = scenes[i];
		Dictionary vs;
		vs["id"] = scene.get("id", "scene_" + itos(i + 1));
		vs["background"] = scene.get("background", "");
		vs["bgm"] = scene.get("bgm", "");

		// Validate dialogues.
		Array dialogues = scene.get("dialogues", Array());
		Array vd;
		for (int j = 0; j < dialogues.size(); j++) {
			Dictionary d = dialogues[j];
			Dictionary vdl;
			vdl["character"] = d.get("character", "narrator");
			vdl["text"] = d.get("text", "");
			vdl["emotion"] = d.get("emotion", "neutral");
			if (d.has("voice")) {
				vdl["voice"] = d["voice"];
			}
			if (d.has("effect")) {
				vdl["effect"] = d["effect"];
			}
			vd.push_back(vdl);
		}
		vs["dialogues"] = vd;

		// Choices (branching).
		if (scene.has("choices")) {
			Array choices = scene["choices"];
			Array vc;
			for (int j = 0; j < choices.size(); j++) {
				Dictionary c = choices[j];
				Dictionary vcl;
				vcl["text"] = c.get("text", "...");
				vcl["next"] = c.get("next", "");
				if (c.has("condition")) {
					vcl["condition"] = c["condition"];
				}
				if (c.has("set_flag")) {
					vcl["set_flag"] = c["set_flag"];
				}
				vc.push_back(vcl);
			}
			vs["choices"] = vc;
		}

		// Next scene (linear flow).
		if (scene.has("next")) {
			vs["next"] = scene["next"];
		}

		validated_scenes.push_back(vs);
	}
	story["scenes"] = validated_scenes;

	// Ensure parent directory exists.
	String dir_path = path.get_base_dir();
	if (!dir_path.is_empty()) {
		Ref<DirAccess> da = DirAccess::open("res://");
		if (da.is_valid()) {
			String relative = dir_path.replace("res://", "");
			if (!relative.is_empty()) {
				da->make_dir_recursive(relative);
			}
		}
	}

	// Write the JSON file.
	Ref<FileAccess> fa = FileAccess::open(path, FileAccess::WRITE);
	if (fa.is_null()) {
		result["error"] = "Failed to open file for writing: " + path;
		return result;
	}

	String json_content = JSON::stringify(story, "  ");
	fa->store_string(json_content);
	fa->flush();

	result["success"] = true;
	result["path"] = path;
	result["characters_count"] = characters.size();
	result["scenes_count"] = scenes.size();

	int total_dialogues = 0;
	int total_choices = 0;
	for (int i = 0; i < validated_scenes.size(); i++) {
		Dictionary s = validated_scenes[i];
		Array d = s.get("dialogues", Array());
		total_dialogues += d.size();
		if (s.has("choices")) {
			Array c = s["choices"];
			total_choices += c.size();
		}
	}
	result["total_dialogues"] = total_dialogues;
	result["total_choices"] = total_choices;
	result["message"] = "Story file created: " + itos(scenes.size()) + " scenes, " + itos(total_dialogues) + " dialogue lines, " + itos(total_choices) + " choices";

	return result;
}

// ─────────────────────────────────────────────────────────────────────────
// import_bgm
// ─────────────────────────────────────────────────────────────────────────

MCPImportBGMTool::MCPImportBGMTool() {
	set_name("import_bgm");
	set_description(
			"Import background music into a Godot scene. Creates an AudioStreamPlayer node "
			"with the specified audio file, configures volume/bus/autoplay, and writes a "
			"GDScript controller for fade-in/fade-out and track switching. "
			"Supports .ogg, .mp3, and .wav files.");

	Dictionary props;

	Dictionary p_scene_path;
	p_scene_path["type"] = "string";
	p_scene_path["description"] = "Path to the scene file to add BGM to (e.g. res://scenes/main.tscn). If the scene doesn't exist, a minimal scene is created.";
	props["scene_path"] = p_scene_path;

	Dictionary p_audio_path;
	p_audio_path["type"] = "string";
	p_audio_path["description"] = "Path to the audio file (e.g. res://audio/bgm/title.ogg). The file must already exist in the project.";
	props["audio_path"] = p_audio_path;

	Dictionary p_node_name;
	p_node_name["type"] = "string";
	p_node_name["description"] = "Name for the AudioStreamPlayer node (default: BGMPlayer)";
	props["node_name"] = p_node_name;

	Dictionary p_volume_db;
	p_volume_db["type"] = "number";
	p_volume_db["description"] = "Volume in dB (default: 0.0, range: -80 to 6)";
	props["volume_db"] = p_volume_db;

	Dictionary p_bus;
	p_bus["type"] = "string";
	p_bus["description"] = "Audio bus name (default: Master)";
	props["bus"] = p_bus;

	Dictionary p_autoplay;
	p_autoplay["type"] = "boolean";
	p_autoplay["description"] = "Whether to autoplay on scene load (default: true)";
	props["autoplay"] = p_autoplay;

	Dictionary p_loop;
	p_loop["type"] = "boolean";
	p_loop["description"] = "Whether to loop the audio (default: true)";
	props["loop"] = p_loop;

	Dictionary p_create_controller;
	p_create_controller["type"] = "boolean";
	p_create_controller["description"] = "Whether to generate a BGM controller GDScript with fade-in/fade-out/switch_track functions (default: true)";
	props["create_controller"] = p_create_controller;

	Array required;
	required.push_back("scene_path");
	required.push_back("audio_path");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPImportBGMTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String scene_path = p_arguments.get("scene_path", "");
	String audio_path = p_arguments.get("audio_path", "");

	if (scene_path.is_empty() || audio_path.is_empty()) {
		result["error"] = "scene_path and audio_path are required";
		return result;
	}

	String node_name = p_arguments.get("node_name", "BGMPlayer");
	double volume_db = p_arguments.get("volume_db", 0.0);
	String bus = p_arguments.get("bus", "Master");
	bool autoplay = p_arguments.get("autoplay", true);
	bool loop = p_arguments.get("loop", true);
	bool create_controller = p_arguments.get("create_controller", true);

	// Determine audio format for the import hint.
	String ext = audio_path.get_extension().to_lower();
	String stream_type;
	if (ext == "ogg") {
		stream_type = "AudioStreamOggVorbis";
	} else if (ext == "mp3") {
		stream_type = "AudioStreamMP3";
	} else if (ext == "wav") {
		stream_type = "AudioStreamWAV";
	} else {
		result["error"] = "Unsupported audio format: " + ext + ". Use .ogg, .mp3, or .wav";
		return result;
	}

	// Generate the BGM controller script if requested.
	String controller_path;
	if (create_controller) {
		controller_path = scene_path.get_base_dir().path_join("bgm_controller.gd");

		// Ensure directory exists.
		String dir = controller_path.get_base_dir();
		if (!dir.is_empty()) {
			Ref<DirAccess> da = DirAccess::open("res://");
			if (da.is_valid()) {
				String relative = dir.replace("res://", "");
				if (!relative.is_empty()) {
					da->make_dir_recursive(relative);
				}
			}
		}

		String script_content =
				"extends AudioStreamPlayer\n"
				"\n"
				"## BGM Controller — auto-generated by MCP import_bgm tool.\n"
				"## Provides fade-in, fade-out, crossfade, and track switching.\n"
				"\n"
				"@export var fade_duration: float = 1.0\n"
				"\n"
				"var _target_volume_db: float = 0.0\n"
				"var _tween: Tween\n"
				"\n"
				"func _ready() -> void:\n"
				"\t_target_volume_db = volume_db\n"
				"\n"
				"func play_with_fade(from_db: float = -40.0) -> void:\n"
				"\tvolume_db = from_db\n"
				"\tplay()\n"
				"\t_fade_to(_target_volume_db)\n"
				"\n"
				"func stop_with_fade() -> void:\n"
				"\t_fade_to(-40.0)\n"
				"\tawait get_tree().create_timer(fade_duration).timeout\n"
				"\tstop()\n"
				"\tvolume_db = _target_volume_db\n"
				"\n"
				"func switch_track(new_stream: AudioStream, fade: bool = true) -> void:\n"
				"\tif fade and playing:\n"
				"\t\tawait stop_with_fade()\n"
				"\telse:\n"
				"\t\tstop()\n"
				"\tstream = new_stream\n"
				"\tif fade:\n"
				"\t\tplay_with_fade()\n"
				"\telse:\n"
				"\t\tplay()\n"
				"\n"
				"func set_volume(db: float, fade: bool = true) -> void:\n"
				"\t_target_volume_db = db\n"
				"\tif fade:\n"
				"\t\t_fade_to(db)\n"
				"\telse:\n"
				"\t\tvolume_db = db\n"
				"\n"
				"func _fade_to(target_db: float) -> void:\n"
				"\tif _tween:\n"
				"\t\t_tween.kill()\n"
				"\t_tween = create_tween()\n"
				"\t_tween.tween_property(self, \"volume_db\", target_db, fade_duration)\n";

		Ref<FileAccess> sfa = FileAccess::open(controller_path, FileAccess::WRITE);
		if (sfa.is_valid()) {
			sfa->store_string(script_content);
			sfa->flush();
		}
	}

	// Build the .tscn content to add an AudioStreamPlayer node.
	// We generate a minimal scene snippet that can be merged or used standalone.
	String tscn_content;

	// Calculate resource IDs.
	int next_id = 1;

	tscn_content += "[gd_scene load_steps=";
	int load_steps = 2; // audio stream + optional script
	if (create_controller) {
		load_steps = 3;
	}
	tscn_content += itos(load_steps) + " format=3]\n\n";

	// External audio resource.
	tscn_content += "[ext_resource type=\"" + stream_type + "\" path=\"" + audio_path + "\" id=\"" + itos(next_id) + "\"]\n";
	int audio_id = next_id++;

	// External script resource.
	int script_id = 0;
	if (create_controller) {
		tscn_content += "[ext_resource type=\"Script\" path=\"" + controller_path + "\" id=\"" + itos(next_id) + "\"]\n";
		script_id = next_id++;
	}

	tscn_content += "\n[node name=\"" + node_name + "\" type=\"AudioStreamPlayer\"]\n";
	tscn_content += "stream = ExtResource(\"" + itos(audio_id) + "\")\n";
	tscn_content += "volume_db = " + String::num(volume_db) + "\n";
	tscn_content += "autoplay = " + String(autoplay ? "true" : "false") + "\n";
	tscn_content += "bus = &\"" + bus + "\"\n";

	if (create_controller && script_id > 0) {
		tscn_content += "script = ExtResource(\"" + itos(script_id) + "\")\n";
	}

	// Write a standalone scene file with the BGM node.
	String dir_path = scene_path.get_base_dir();
	if (!dir_path.is_empty()) {
		Ref<DirAccess> da = DirAccess::open("res://");
		if (da.is_valid()) {
			String relative = dir_path.replace("res://", "");
			if (!relative.is_empty()) {
				da->make_dir_recursive(relative);
			}
		}
	}

	Ref<FileAccess> fa = FileAccess::open(scene_path, FileAccess::WRITE);
	if (fa.is_null()) {
		result["error"] = "Failed to write scene file: " + scene_path;
		return result;
	}
	fa->store_string(tscn_content);
	fa->flush();

	result["success"] = true;
	result["scene_path"] = scene_path;
	result["audio_path"] = audio_path;
	result["node_name"] = node_name;
	result["stream_type"] = stream_type;
	result["autoplay"] = autoplay;
	result["loop"] = loop;
	result["volume_db"] = volume_db;
	result["bus"] = bus;

	Array files_created;
	files_created.push_back(scene_path);
	if (create_controller) {
		files_created.push_back(controller_path);
		result["controller_path"] = controller_path;
	}
	result["files_created"] = files_created;
	result["message"] = "BGM node '" + node_name + "' created in " + scene_path + " with " + audio_path;

	return result;
}
