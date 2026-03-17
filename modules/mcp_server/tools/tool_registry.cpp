/**************************************************************************/
/*  tool_registry.cpp                                                     */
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

#include "tool_registry.h"

#include "../mcp_server.h"
#include "animation_tools.h"
#include "content_tools.h"
#include "execution_tools.h"
#include "introspection_tools.h"
#include "project_tools.h"
#include "scene_tools.h"
#include "script_tools.h"

#ifdef TOOLS_ENABLED
#include "editor_tools.h"
#endif

void register_all_mcp_tools(MCPServer *p_server) {
	// Scene tools.
	{
		Ref<MCPGetSceneTreeTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPCreateNodeTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPDeleteNodeTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPModifyNodeTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPSaveSceneTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPLoadSceneTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// Script tools.
	{
		Ref<MCPCreateScriptTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPEditScriptTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPValidateScriptTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPGetScriptSymbolsTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPAttachScriptTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPGetScriptMetadataTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPCreateScriptTemplateTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// Project tools.
	{
		Ref<MCPGetProjectStructureTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPGetProjectSettingsTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPSetProjectSettingTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPListProjectFilesTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPListProjectResourcesTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// Introspection tools.
	{
		Ref<MCPIntrospectClassTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPListClassesTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// Scene builder & signal tools.
	{
		Ref<MCPBuildSceneTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPConnectSignalTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// File & input tools.
	{
		Ref<MCPWriteFileTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPConfigureInputMapTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPValidateProjectTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// Animation tools.
	{
		Ref<MCPCreateAnimationTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// Execution tools.
	{
		Ref<MCPGetErrorsTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPRunSceneTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPGetDebugOutputTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}

	// Content tools (story generation, BGM import).
	{
		Ref<MCPGenerateStoryTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPImportBGMTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
}

void register_editor_mcp_tools(MCPServer *p_server) {
#ifdef TOOLS_ENABLED
	{
		Ref<MCPGetEditorStateTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPTakeScreenshotTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPExecuteEditorScriptTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPCreateResourceTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPGetSelectedNodeTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
	{
		Ref<MCPOpenSceneTool> tool;
		tool.instantiate();
		p_server->register_tool(tool);
	}
#endif
}
