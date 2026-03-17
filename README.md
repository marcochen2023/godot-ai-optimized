# AI-Optimized Godot Engine

<p align="center">
  <a href="https://godotengine.org">
    <img src="logo_outlined.svg" width="400" alt="Godot Engine logo">
  </a>
</p>

<p align="center">
  <strong>English</strong> | <a href="README.zh-TW.md">繁體中文</a>
</p>

## Overview

This is a fork of the [Godot Engine](https://godotengine.org) with **built-in AI tooling** via the [Model Context Protocol (MCP)](https://modelcontextprotocol.io/). It enables AI-assisted game development directly from the editor — no plugins or external setup required.

With this fork, you can use **Claude Code** (or any MCP-compatible AI client) to:
- Create complete game projects from natural language descriptions
- Build scenes, write scripts, and configure input maps automatically
- Debug and fix errors with a single command
- Generate visual novel / AVG / Galgame story data
- Import and manage background music with auto-generated controllers

## Key Features

### Native MCP Server (C++ Module)

A high-performance MCP server built directly into the engine as a C++ module (`modules/mcp_server/`). It starts automatically when the editor launches — zero configuration needed.

- **Transport**: WebSocket (port 6550) or stdio
- **Protocol**: JSON-RPC 2.0 with full MCP specification
- **36 MCP Tools** across 7 categories
- **12 MCP Resources** for project/editor introspection
- **3 MCP Prompts** for guided workflows

### MCP Tools (36 total)

| Category | Tools |
|----------|-------|
| **Scene** | `get_scene_tree`, `create_node`, `delete_node`, `modify_node`, `save_scene`, `load_scene`, `build_scene`, `connect_signal` |
| **Script** | `create_script`, `edit_script`, `validate_script`, `get_script_symbols`, `attach_script`, `get_script_metadata`, `create_script_template` |
| **Project** | `get_project_structure`, `get_project_settings`, `set_project_setting`, `list_project_files`, `list_project_resources`, `write_file`, `configure_input_map`, `validate_project` |
| **Introspection** | `introspect_class`, `list_classes` |
| **Animation** | `create_animation` |
| **Content** | `generate_story`, `import_bgm` |
| **Execution** | `get_errors`, `run_scene`, `get_debug_output` |
| **Editor** | `get_editor_state`, `take_screenshot`, `execute_editor_script`, `create_resource`, `get_selected_node`, `open_scene` |

### Zero-Config Claude Code Integration

When the editor starts, it automatically generates `.mcp.json` in your project root. Just run Claude Code from your Godot project directory — it discovers the MCP server instantly.

```bash
# 1. Open your project in the AI-Optimized Godot Editor
# 2. In a terminal, navigate to your project folder
cd your-godot-project/
# 3. Run Claude Code — it auto-connects to the MCP server
claude
```

### One-Command Debugging

Tell Claude Code "debug" or "fix errors" and it will automatically:
1. Scan all errors from the Godot editor
2. Retrieve debug/console output
3. Run a full project validation
4. Fix each issue sequentially
5. Re-validate to confirm zero errors

### Story Generation for Visual Novels

The `generate_story` tool creates structured narrative data for AVG/Galgame/Visual Novel games:

```json
{
  "path": "res://story/chapter1.json",
  "title": "Chapter 1",
  "characters": [
    {"name": "Sakura", "display_name": "櫻", "color": "#ff88aa"}
  ],
  "scenes": [
    {
      "id": "scene_1",
      "dialogues": [
        {"character": "Sakura", "text": "Hello!", "emotion": "happy"}
      ],
      "choices": [
        {"text": "Option A", "next": "scene_2a"},
        {"text": "Option B", "next": "scene_2b"}
      ]
    }
  ]
}
```

### Background Music Import

The `import_bgm` tool adds AudioStreamPlayer nodes to scenes with auto-generated BGM controller scripts featuring fade-in/out and track switching.

## Build from Source

```bash
# Prerequisites: Python 3.6+, SCons, Visual Studio Build Tools (Windows)
scons platform=windows target=editor -j8
```

The compiled editor will be at `bin/godot.windows.editor.x86_64.exe`.

For other platforms, see the [official Godot compilation docs](https://docs.godotengine.org/en/latest/engine_details/development/compiling).

## Architecture

```
modules/
├── mcp_server/          # C++ MCP server module
│   ├── tools/           # 36 MCP tool implementations
│   ├── cli/             # CLI validation, linting, API dump
│   ├── scene_json/      # Bidirectional .tscn <-> JSON conversion
│   ├── hot_reload/      # File watching and hot reload
│   └── editor/          # Editor plugin (auto-start, .mcp.json generation)
├── gdtest/              # GDScript unit testing framework
└── gdscript/
    └── language_server/ # Enhanced LSP (semantic tokens, inlay hints)
```

Two complementary access paths:
- **C++ MCP module** (port 6550) — Direct MCP protocol, no external dependencies, for Claude Code CLI
- **GDScript addon** (port 9080) — Richer editor integration via EditorInterface, works with Claude Desktop

## CLI Tools

```bash
godot --validate-scripts --path /your/project    # Validate all GDScript files
godot --lint-gdscript --path /your/project       # Lint GDScript files
godot --export-scene-json res://scene.tscn out.json --path /your/project
godot --dump-api-json api.json                   # Dump engine API to JSON
godot --run-gdtests --path /your/project         # Run GDTest unit tests
```

## Documentation

- **[Getting Started Guide](docs/getting-started-guide.html)** — Interactive HTML guide with examples
- **[CLAUDE.md](CLAUDE.md)** — Complete MCP tool reference for AI clients

## Based on Godot Engine

This fork is based on [Godot Engine](https://github.com/godotengine/godot), a free and open-source game engine under the [MIT license](https://godotengine.org/license).

## License

MIT License — same as upstream Godot Engine. See [LICENSE.txt](LICENSE.txt) for details.
