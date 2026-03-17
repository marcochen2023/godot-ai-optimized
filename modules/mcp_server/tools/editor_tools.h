/**************************************************************************/
/*  editor_tools.h                                                        */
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

#ifdef TOOLS_ENABLED

// get_editor_state — Returns the current editor state (selected nodes, open scenes, etc.)
class MCPGetEditorStateTool : public MCPTool {
public:
	MCPGetEditorStateTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// take_screenshot — Captures a screenshot of the editor viewport.
class MCPTakeScreenshotTool : public MCPTool {
public:
	MCPTakeScreenshotTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// execute_editor_script — Execute arbitrary GDScript in the editor context.
class MCPExecuteEditorScriptTool : public MCPTool {
public:
	MCPExecuteEditorScriptTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// create_resource — Create a Resource subclass with properties.
class MCPCreateResourceTool : public MCPTool {
public:
	MCPCreateResourceTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// get_selected_node — Get detailed info about the currently selected node.
class MCPGetSelectedNodeTool : public MCPTool {
public:
	MCPGetSelectedNodeTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// open_scene — Open a scene file in the editor.
class MCPOpenSceneTool : public MCPTool {
public:
	MCPOpenSceneTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

#endif // TOOLS_ENABLED
