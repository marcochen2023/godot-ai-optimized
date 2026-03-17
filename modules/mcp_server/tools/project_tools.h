/**************************************************************************/
/*  project_tools.h                                                       */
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

// get_project_structure — Returns the full file tree under res://.
class MCPGetProjectStructureTool : public MCPTool {
public:
	MCPGetProjectStructureTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;

private:
	Dictionary _scan_directory(const String &p_path, int p_depth, int p_max_depth);
};

// get_project_settings — Returns project settings.
class MCPGetProjectSettingsTool : public MCPTool {
public:
	MCPGetProjectSettingsTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// set_project_setting — Modifies a project setting.
class MCPSetProjectSettingTool : public MCPTool {
public:
	MCPSetProjectSettingTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// list_project_files — List files filtered by extension.
class MCPListProjectFilesTool : public MCPTool {
public:
	MCPListProjectFilesTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;

private:
	void _collect_files(const String &p_path, const String &p_extension, Array &r_files);
};

// list_project_resources — Categorize project resources by type.
class MCPListProjectResourcesTool : public MCPTool {
public:
	MCPListProjectResourcesTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;

private:
	void _collect_resources(const String &p_path, Dictionary &r_categories);
};

// write_file — Write any text file to the project filesystem.
class MCPWriteFileTool : public MCPTool {
public:
	MCPWriteFileTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// configure_input_map — Set up input actions with keyboard/gamepad events.
class MCPConfigureInputMapTool : public MCPTool {
public:
	MCPConfigureInputMapTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;
};

// validate_project — Validate entire project (scripts, scenes, resources, settings).
class MCPValidateProjectTool : public MCPTool {
public:
	MCPValidateProjectTool();
	virtual Dictionary execute(const Dictionary &p_arguments) override;

private:
	void _validate_scripts(const String &p_path, Array &r_errors);
	void _validate_scenes(const String &p_path, Array &r_errors);
	void _collect_gd_files(const String &p_path, Array &r_files);
	void _collect_tscn_files(const String &p_path, Array &r_files);
};
