/**************************************************************************/
/*  prompt_providers.cpp                                                 */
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

#include "prompt_providers.h"

#include "../mcp_server.h"

// Helper to build an argument definition.
static Dictionary _make_arg(const char *p_name, const char *p_description, bool p_required = false) {
	Dictionary arg;
	arg["name"] = p_name;
	arg["description"] = p_description;
	arg["required"] = p_required;
	return arg;
}

// Helper to build a message.
static Dictionary _make_message(const char *p_role, const String &p_content) {
	Dictionary msg;
	msg["role"] = p_role;
	Dictionary content;
	content["type"] = "text";
	content["text"] = p_content;
	msg["content"] = content;
	return msg;
}

// --- MCPGenerateGamePrompt ---

MCPGenerateGamePrompt::MCPGenerateGamePrompt() {
	set_name("generate_game");
	set_description("Step-by-step recipe for generating a complete Godot game project from a description.");

	Array args;
	args.push_back(_make_arg("game_description", "Description of the game to generate (e.g. 'a simple platformer with a player that can jump and collect coins')", true));
	args.push_back(_make_arg("game_type", "Type: platformer, topdown, puzzle, endless_runner, visual_novel, rpg (default: platformer)", false));
	args.push_back(_make_arg("dimension", "2d or 3d (default: 2d)", false));
	set_arguments(args);
}

Dictionary MCPGenerateGamePrompt::get_prompt(const Dictionary &p_arguments) {
	Dictionary result;

	String game_description = p_arguments.get("game_description", "a simple game");
	String game_type = p_arguments.get("game_type", "platformer");
	String dimension = p_arguments.get("dimension", "2d");

	String prompt = String() +
			"You are generating a complete Godot game project. Follow these steps exactly:\n\n"
			"## Game Specification\n"
			"- **Description**: " + game_description + "\n"
			"- **Type**: " + game_type + "\n"
			"- **Dimension**: " + dimension + "\n\n"
			"## Step 1: Project Setup\n"
			"Use `write_file` to create `project.godot` with:\n"
			"- Project name from description\n"
			"- Window size appropriate for game type (e.g. 1280x720 for " + dimension + ")\n"
			"- Renderer: `mobile` for 2D, `forward_plus` for 3D\n"
			"- Main scene path: `res://scenes/main.tscn`\n\n"
			"## Step 2: Discover Available Classes\n"
			"Use `introspect_class` to check available properties/methods for key nodes:\n"
			"- For " + dimension + " " + game_type + ", check the relevant body/sprite/camera classes\n"
			"- Use `list_classes` with parent_class filter to find appropriate node types\n"
			"- Check `godot://api/node_types` resource for quick reference\n"
			"- Check `godot://api/property_hints` for correct property value formats\n\n"
			"## Step 3: Create Scripts\n"
			"Use `write_file` for each GDScript file. Key scripts:\n"
			"- Player controller (movement, input handling)\n"
			"- Game manager (score, lives, game state)\n"
			"- Enemy/obstacle behavior (if applicable)\n"
			"- UI controller (HUD, menus)\n"
			"Each script should `extends` the correct base class.\n\n"
			"## Step 4: Build Scenes\n"
			"Use `build_scene` for each .tscn with full node trees:\n"
			"- **Main scene**: root node + Camera + game world + UI layer\n"
			"- **Player scene**: CharacterBody" + (dimension == "3d" ? "3D" : "2D") + " + CollisionShape + Sprite/Mesh\n"
			"- **Level scene**: Static geometry, spawn points, collectibles\n"
			"- **UI scene**: HUD elements (score, lives), menus\n"
			"Include `scripts` dict in build_scene to auto-attach scripts.\n\n"
			"## Step 5: Configure Input\n"
			"Use `configure_input_map` to set up:\n"
			"- Movement actions (move_left, move_right, move_up, move_down)\n"
			"- Action buttons (jump, attack, interact)\n"
			"- UI actions (pause, menu)\n"
			"Map to both keyboard and gamepad.\n\n"
			"## Step 6: Validate\n"
			"Use `validate_project` with all checks to verify:\n"
			"- Scripts parse correctly\n"
			"- Scenes load without errors\n"
			"- Main scene is set and exists\n"
			"- Fix any reported issues\n\n"
			"## Important Notes\n"
			"- Always use `introspect_class` before setting properties to verify they exist\n"
			"- Use `godot://api/property_hints` to format values correctly\n"
			"- Test each script with `validate_script` after creation\n"
			"- Use ColorRect or simple shapes as placeholders for art assets\n"
			"- Keep the project self-contained — no external dependencies\n";

	Array messages;
	messages.push_back(_make_message("user", prompt));

	result["description"] = "Generate a " + dimension + " " + game_type + " game: " + game_description;
	result["messages"] = messages;
	return result;
}

// --- MCPCreateScenePrompt ---

MCPCreateScenePrompt::MCPCreateScenePrompt() {
	set_name("create_scene");
	set_description("Instructions for building a Godot scene with nodes, scripts, and signal connections.");

	Array args;
	args.push_back(_make_arg("scene_description", "Description of the scene to create", true));
	args.push_back(_make_arg("root_type", "Root node type (e.g. Node2D, Control, Node3D). Default: Node2D", false));
	args.push_back(_make_arg("save_path", "Where to save the scene (e.g. res://scenes/player.tscn)", false));
	set_arguments(args);
}

Dictionary MCPCreateScenePrompt::get_prompt(const Dictionary &p_arguments) {
	Dictionary result;

	String scene_description = p_arguments.get("scene_description", "a game scene");
	String root_type = p_arguments.get("root_type", "Node2D");
	String save_path = p_arguments.get("save_path", "res://scenes/scene.tscn");

	String prompt = String() +
			"Build a Godot scene: " + scene_description + "\n\n"
			"## Instructions\n"
			"1. Use `introspect_class " + root_type + "` to check available properties\n"
			"2. For each child node type, use `introspect_class` to verify properties exist\n"
			"3. Check `godot://api/property_hints` for correct value formats\n"
			"4. Use `build_scene` with:\n"
			"   - `path`: \"" + save_path + "\"\n"
			"   - `nodes`: array of {name, type, parent, properties}\n"
			"     - First node: {name: \"Root\", type: \"" + root_type + "\", parent: null}\n"
			"     - Children: {parent: \"Root\"} or nested paths like \"Root/Player\"\n"
			"   - `connections`: array of {source, signal, target, method}\n"
			"   - `scripts`: dict mapping node paths to script content\n\n"
			"## Property Format Guide\n"
			"- Vector2: {\"x\": 100, \"y\": 200}\n"
			"- Color: {\"r\": 1.0, \"g\": 0.0, \"b\": 0.0, \"a\": 1.0}\n"
			"- Resource paths: \"res://path/to/resource\"\n"
			"- Enums: use integer values (check introspect_class for valid values)\n\n"
			"## Validation\n"
			"After building, use `validate_project` with checks=[\"scenes\"] to verify.\n";

	Array messages;
	messages.push_back(_make_message("user", prompt));

	result["description"] = "Create scene: " + scene_description;
	result["messages"] = messages;
	return result;
}

// --- MCPGodotAPIReferencePrompt ---

MCPGodotAPIReferencePrompt::MCPGodotAPIReferencePrompt() {
	set_name("godot_api_reference");
	set_description("Quick reference for Godot classes relevant to a specific topic or task.");

	Array args;
	args.push_back(_make_arg("topic", "Topic to get API reference for (e.g. '2d physics', 'ui controls', 'audio', 'animation', 'navigation')", true));
	set_arguments(args);
}

Dictionary MCPGodotAPIReferencePrompt::get_prompt(const Dictionary &p_arguments) {
	Dictionary result;

	String topic = p_arguments.get("topic", "general");

	String prompt = String() +
			"Provide a Godot API quick reference for: " + topic + "\n\n"
			"## Instructions\n"
			"1. Use `list_classes` with appropriate parent_class filter to find relevant classes:\n"
			"   - 2D physics → parent_class: PhysicsBody2D, Area2D\n"
			"   - 3D physics → parent_class: PhysicsBody3D, Area3D\n"
			"   - UI/controls → parent_class: Control\n"
			"   - Audio → parent_class: AudioStreamPlayer\n"
			"   - Animation → check AnimationPlayer, AnimationTree, Tween\n"
			"   - Navigation → parent_class: NavigationAgent2D/3D\n"
			"2. For each relevant class, use `introspect_class` to get:\n"
			"   - Key properties with their types and valid values\n"
			"   - Important methods with signatures\n"
			"   - Signals that can be connected\n"
			"3. Read `godot://api/node_types` for common usage patterns\n"
			"4. Read `godot://api/property_hints` for type formatting\n\n"
			"Present the information as a concise reference guide.\n";

	Array messages;
	messages.push_back(_make_message("user", prompt));

	result["description"] = "Godot API reference for: " + topic;
	result["messages"] = messages;
	return result;
}

// --- Registration ---

void register_all_mcp_prompts(MCPServer *p_server) {
	{
		Ref<MCPGenerateGamePrompt> prompt;
		prompt.instantiate();
		p_server->register_prompt(prompt);
	}
	{
		Ref<MCPCreateScenePrompt> prompt;
		prompt.instantiate();
		p_server->register_prompt(prompt);
	}
	{
		Ref<MCPGodotAPIReferencePrompt> prompt;
		prompt.instantiate();
		p_server->register_prompt(prompt);
	}
}
