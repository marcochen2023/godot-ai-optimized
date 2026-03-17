/**************************************************************************/
/*  script_tools.h                                                        */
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

// create_script — Creates a new GDScript file.
class MCPCreateScriptTool : public MCPTool {
public:
	MCPCreateScriptTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// edit_script — Overwrites a script file's content.
class MCPEditScriptTool : public MCPTool {
public:
	MCPEditScriptTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// validate_script — Parses and validates a GDScript file, returning structured errors.
class MCPValidateScriptTool : public MCPTool {
public:
	MCPValidateScriptTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// get_script_symbols — Returns functions, variables, signals, and classes from a script.
class MCPGetScriptSymbolsTool : public MCPTool {
public:
	MCPGetScriptSymbolsTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// attach_script — Attaches a script to a node.
class MCPAttachScriptTool : public MCPTool {
public:
	MCPAttachScriptTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// get_script_metadata — Extract class_name, extends, methods, signals, constants from a script.
class MCPGetScriptMetadataTool : public MCPTool {
public:
	MCPGetScriptMetadataTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// create_script_template — Generate GDScript boilerplate with configurable sections.
class MCPCreateScriptTemplateTool : public MCPTool {
public:
	MCPCreateScriptTemplateTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};
