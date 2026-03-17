# AI-Optimized Godot Engine Fork

This is a fork of the Godot Engine with built-in AI tooling via the Model Context Protocol (MCP).

## Build

```bash
scons platform=windows target=editor -j8
```

## MCP Server (C++ Module)

The `modules/mcp_server/` module provides a native MCP server accessible via WebSocket (port 6550) or stdio transport. It implements JSON-RPC 2.0 with the MCP protocol specification.

### MCP Tools (36 total)

**Scene Tools**: `get_scene_tree`, `create_node`, `delete_node`, `modify_node`, `save_scene`, `load_scene`, `build_scene`, `connect_signal`

**Script Tools**: `create_script`, `edit_script`, `validate_script`, `get_script_symbols`, `attach_script`, `get_script_metadata`, `create_script_template`

**Project Tools**: `get_project_structure`, `get_project_settings`, `set_project_setting`, `list_project_files`, `list_project_resources`, `write_file`, `configure_input_map`, `validate_project`

**Introspection Tools**: `introspect_class`, `list_classes`

**Animation Tools**: `create_animation`

**Content Tools**: `generate_story`, `import_bgm`

**Execution Tools**: `get_errors`, `run_scene`, `get_debug_output`

**Editor Tools** (editor builds only): `get_editor_state`, `take_screenshot`, `execute_editor_script`, `create_resource`, `get_selected_node`, `open_scene`

### MCP Resources (12 total)

**Project**: `godot://scenes`, `godot://scripts`, `godot://project/structure`, `godot://project/settings`, `godot://project/resources`

**API Reference**: `godot://classes`, `godot://api/node_types`, `godot://api/property_hints`

**Editor** (editor builds only): `godot://editor/state`, `godot://scene/current`, `godot://editor/selected_node`, `godot://editor/current_script`

### MCP Prompts (3 total)

- `generate_game` — Step-by-step recipe for generating a complete game project. Args: `game_description`, `game_type`, `dimension`
- `create_scene` — Instructions for building a scene with nodes, scripts, connections. Args: `scene_description`, `root_type`, `save_path`
- `godot_api_reference` — Quick reference for Godot classes relevant to a topic. Args: `topic`

### Tool Reference

#### `build_scene`
Build a complete scene from JSON description and save as .tscn. One call creates an entire scene with nodes, scripts, and connections.
```json
{
  "path": "res://scenes/player.tscn",
  "nodes": [
    {"name": "Player", "type": "CharacterBody2D", "parent": null, "properties": {"motion_mode": 0}},
    {"name": "Sprite", "type": "Sprite2D", "parent": "Player"},
    {"name": "Collision", "type": "CollisionShape2D", "parent": "Player"}
  ],
  "connections": [
    {"source": "Player", "signal": "body_entered", "target": "Player", "method": "_on_body_entered"}
  ],
  "scripts": {
    "Player": "extends CharacterBody2D\n\nvar speed = 200.0\n\nfunc _physics_process(delta):\n\tvelocity = Input.get_vector(\"move_left\", \"move_right\", \"move_up\", \"move_down\") * speed\n\tmove_and_slide()\n"
  }
}
```

#### `write_file`
Write any text file to the project. Creates parent directories automatically.
```json
{"path": "res://project.godot", "content": "[application]\nconfig/name=\"My Game\"\nrun/main_scene=\"res://scenes/main.tscn\"\n[display]\nwindow/size/viewport_width=1280\nwindow/size/viewport_height=720"}
```

#### `introspect_class`
Returns complete API info for a Godot class: properties, methods, signals, enums, constants.
```json
{"class_name": "CharacterBody2D", "include_inherited": true, "category": "properties"}
```

#### `configure_input_map`
Set up input actions with keyboard/gamepad events. Persists to project.godot.
```json
{
  "actions": {
    "move_left": {"deadzone": 0.5, "events": [{"type": "key", "keycode": "A"}, {"type": "joypad_axis", "axis": 0, "axis_value": -1.0}]},
    "jump": {"deadzone": 0.5, "events": [{"type": "key", "keycode": "Space"}, {"type": "joypad_button", "button_index": 0}]}
  }
}
```

#### `validate_project`
Validate entire project. Returns structured pass/fail report.
```json
{"checks": ["scripts", "scenes", "resources", "settings"]}
```

#### `generate_story`
Generate structured narrative data for visual novel / AVG / Galgame games. Creates a JSON story file with chapters, characters, dialogues, choices, and branching paths.
```json
{
  "path": "res://story/chapter1.json",
  "title": "Chapter 1: The Beginning",
  "characters": [
    {"name": "Sakura", "display_name": "櫻", "color": "#ff88aa", "description": "Main heroine"},
    {"name": "Takeshi", "display_name": "武", "color": "#4488ff", "description": "Protagonist"}
  ],
  "scenes": [
    {
      "id": "scene_1", "background": "school_gate", "bgm": "morning",
      "dialogues": [
        {"character": "Sakura", "text": "早安！今天天氣真好呢。", "emotion": "happy"},
        {"character": "Takeshi", "text": "嗯，是啊。", "emotion": "neutral"}
      ],
      "choices": [
        {"text": "和她一起走", "next": "scene_2a"},
        {"text": "自己先走", "next": "scene_2b"}
      ]
    }
  ],
  "metadata": {"author": "GameDev", "language": "zh-TW"}
}
```

#### `import_bgm`
Import background music into a scene with AudioStreamPlayer. Auto-generates a BGM controller script with fade-in/out and track switching.
```json
{
  "scene_path": "res://scenes/title.tscn",
  "audio_path": "res://audio/bgm/title_theme.ogg",
  "node_name": "BGMPlayer",
  "volume_db": -5.0,
  "autoplay": true,
  "loop": true,
  "create_controller": true
}
```

#### `create_animation`
Create animation as .tres resource with value/bezier/method tracks and keyframes.
```json
{
  "path": "res://animations/walk.tres",
  "name": "walk",
  "length": 1.0,
  "loop_mode": "linear",
  "tracks": [
    {"type": "value", "node_path": "Sprite2D:frame", "keyframes": [{"time": 0.0, "value": 0}, {"time": 0.5, "value": 1}]}
  ]
}
```

### Claude Code Setup

1. Open Godot Editor with this fork (MCP server starts automatically on port 6550)
2. `.mcp.json` is **auto-generated** in the project root when the editor starts — no manual setup needed
3. Run Claude Code from your Godot project directory — it auto-discovers the MCP server

### Debug Workflow (除錯工具)

When the user says **"除錯工具"**, **"幫我除錯"**, **"debug"**, or **"fix errors"**, you MUST follow this workflow automatically:

1. **Scan errors** — Call MCP tool `get_errors` to retrieve all current errors from the Godot editor
2. **Get debug output** — Call MCP tool `get_debug_output` to retrieve runtime debug/console output
3. **Validate project** — Call MCP tool `validate_project` with `{"checks": ["scripts", "scenes", "resources", "settings"]}` for a comprehensive project health check
4. **Analyze** — Review all errors, warnings, and validation failures. Group them by severity and file
5. **Fix sequentially** — Fix each error one by one, starting with the most critical:
   - For script errors: use `edit_script` to fix the code, then `validate_script` to confirm
   - For scene errors: use `modify_node`, `connect_signal`, or `build_scene` as needed
   - For resource errors: use `create_resource` or `write_file` to fix missing resources
   - For project settings errors: use `set_project_setting` to correct configuration
6. **Re-validate** — After all fixes, call `validate_project` again to confirm zero errors
7. **Report** — Summarize what was found and fixed to the user

This workflow should run as a single automated sequence — do not ask the user to confirm each step.

### Automated Game Generation Workflow

Claude Code can generate complete game projects using this workflow:

1. **`prompts/get generate_game`** — Get step-by-step instructions for the game type
2. **`write_file`** — Create `project.godot` with correct settings
3. **`introspect_class`** / **`list_classes`** — Discover Godot API at runtime
4. **`write_file`** — Create GDScript files for game logic
5. **`build_scene`** — Create complete scenes with nodes, scripts, connections
6. **`configure_input_map`** — Set up keyboard/gamepad input actions
7. **`create_animation`** — Create animation resources
8. **`validate_project`** — Verify everything works

### CLI Tools

```bash
# Validate all GDScript files
godot --validate-scripts --path /your/project

# Lint GDScript files
godot --lint-gdscript --path /your/project

# Export scene to JSON
godot --export-scene-json res://scene.tscn output.json --path /your/project

# Import JSON to scene
godot --import-scene-json input.json res://scene.tscn --path /your/project

# Dump engine API to JSON
godot --dump-api-json api.json

# Run GDTest unit tests
godot --run-gdtests --path /your/project

# JSON Lines output for all CLI tools
godot --validate-scripts --json-output --path /your/project
```

## GDScript Addon (Godot-MCP)

Bundled at `misc/dist/addons/godot_mcp/`. This is a GDScript EditorPlugin that runs a WebSocket server on port 9080 with richer editor integration (undo/redo, EditorInterface access, execute_editor_script).

### Setup for Claude Desktop

1. Copy `misc/dist/addons/godot_mcp/` to your project's `addons/` folder
2. Enable the plugin in Project > Project Settings > Plugins
3. Install the Node.js MCP server: `cd misc/dist/mcp_server/server && npm install`
4. Add to Claude Desktop config (`claude_desktop_config.json`):
```json
{
  "mcpServers": {
    "godot-mcp-addon": {
      "command": "node",
      "args": ["dist/index.js"],
      "cwd": "/path/to/misc/dist/mcp_server/server"
    }
  }
}
```

## Architecture

Two complementary access paths:

- **C++ MCP module** (port 6550) — Direct MCP protocol, no external dependencies, for Claude Code CLI
- **GDScript addon** (port 9080) — Richer editor integration via EditorInterface, works with the external Node.js MCP server for Claude Desktop

## Key Modules

- `modules/mcp_server/` — C++ MCP server with WebSocket/stdio transport
- `modules/mcp_server/tools/` — MCP tool implementations (34 tools)
- `modules/mcp_server/tools/resource_providers.cpp` — MCP resource providers (12 resources)
- `modules/mcp_server/tools/prompt_providers.cpp` — MCP prompt providers (3 prompts)
- `modules/mcp_server/cli/` — CLI validation, linting, API dump
- `modules/mcp_server/scene_json/` — Bidirectional .tscn to JSON conversion
- `modules/mcp_server/hot_reload/` — File watching and hot reload notifications
- `modules/gdtest/` — GDScript unit testing framework
- `modules/gdscript/language_server/` — Enhanced LSP (semantic tokens, inlay hints)
