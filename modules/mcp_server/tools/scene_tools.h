/**************************************************************************/
/*  scene_tools.h                                                         */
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

#include "../mcp_tool.h"

#include "scene/main/node.h"

// get_scene_tree — Returns the full scene tree as JSON.
class MCPGetSceneTreeTool : public MCPTool {
public:
	MCPGetSceneTreeTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;

private:
	Dictionary _node_to_json(Node *p_node, int p_depth, int p_max_depth);
};

// create_node — Creates a new node and adds it to the scene tree.
class MCPCreateNodeTool : public MCPTool {
public:
	MCPCreateNodeTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// delete_node — Removes a node from the scene tree.
class MCPDeleteNodeTool : public MCPTool {
public:
	MCPDeleteNodeTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// modify_node — Modifies properties of an existing node.
class MCPModifyNodeTool : public MCPTool {
public:
	MCPModifyNodeTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// save_scene — Saves the current scene to disk.
class MCPSaveSceneTool : public MCPTool {
public:
	MCPSaveSceneTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// load_scene — Loads a scene file.
class MCPLoadSceneTool : public MCPTool {
public:
	MCPLoadSceneTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// build_scene — Build a complete scene from JSON description and save as .tscn.
class MCPBuildSceneTool : public MCPTool {
public:
	MCPBuildSceneTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// connect_signal — Connect a signal between two nodes in the live scene tree.
class MCPConnectSignalTool : public MCPTool {
public:
	MCPConnectSignalTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};
