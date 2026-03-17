/**************************************************************************/
/*  resource_providers.h                                                  */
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

#pragma once

#include "../mcp_resource.h"

class MCPServer;

// godot/scenes — List all scene files in the project.
class MCPScenesResource : public MCPResource {
public:
	MCPScenesResource();
	virtual Dictionary read() override;
};

// godot/scripts — List all script files in the project.
class MCPScriptsResource : public MCPResource {
public:
	MCPScriptsResource();
	virtual Dictionary read() override;
};

// godot/project/structure — Full project directory tree.
class MCPProjectStructureResource : public MCPResource {
public:
	MCPProjectStructureResource();
	virtual Dictionary read() override;

private:
	Dictionary _scan_dir(const String &p_path, int p_depth, int p_max_depth);
};

// godot/project/settings — Key project settings.
class MCPProjectSettingsResource : public MCPResource {
public:
	MCPProjectSettingsResource();
	virtual Dictionary read() override;
};

// godot/project/resources — Categorized resource listing.
class MCPProjectResourcesResource : public MCPResource {
public:
	MCPProjectResourcesResource();
	virtual Dictionary read() override;

private:
	void _collect(const String &p_path, Dictionary &r_categories);
};

// godot://classes — Hierarchical class listing organized by category.
class MCPClassesResource : public MCPResource {
public:
	MCPClassesResource();
	virtual Dictionary read() override;
};

// godot://api/node_types — Quick-reference of common node types.
class MCPNodeTypesResource : public MCPResource {
public:
	MCPNodeTypesResource();
	virtual Dictionary read() override;
};

// godot://api/property_hints — Type mapping reference for Godot property types.
class MCPPropertyHintsResource : public MCPResource {
public:
	MCPPropertyHintsResource();
	virtual Dictionary read() override;
};

#ifdef TOOLS_ENABLED

// godot/editor/state — Current editor state.
class MCPEditorStateResource : public MCPResource {
public:
	MCPEditorStateResource();
	virtual Dictionary read() override;
};

// godot/scene/current — Current edited scene info.
class MCPCurrentSceneResource : public MCPResource {
public:
	MCPCurrentSceneResource();
	virtual Dictionary read() override;
};

// godot/editor/selected_node — Currently selected node info.
class MCPSelectedNodeResource : public MCPResource {
public:
	MCPSelectedNodeResource();
	virtual Dictionary read() override;
};

// godot/editor/current_script — Currently open script.
class MCPCurrentScriptResource : public MCPResource {
public:
	MCPCurrentScriptResource();
	virtual Dictionary read() override;
};

#endif // TOOLS_ENABLED

// Register all MCP resources with the server.
void register_all_mcp_resources(MCPServer *p_server);
void register_editor_mcp_resources(MCPServer *p_server);
