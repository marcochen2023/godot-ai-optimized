/**************************************************************************/
/*  prompt_providers.h                                                   */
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

#include "../mcp_prompt.h"

class MCPServer;

// generate_game — Step-by-step recipe for generating a complete Godot game project.
class MCPGenerateGamePrompt : public MCPPrompt {
public:
	MCPGenerateGamePrompt();
	virtual Dictionary get_prompt(const Dictionary &p_arguments) override;
};

// create_scene — Instructions for building a scene with nodes, scripts, and connections.
class MCPCreateScenePrompt : public MCPPrompt {
public:
	MCPCreateScenePrompt();
	virtual Dictionary get_prompt(const Dictionary &p_arguments) override;
};

// godot_api_reference — Quick reference for Godot classes relevant to a topic.
class MCPGodotAPIReferencePrompt : public MCPPrompt {
public:
	MCPGodotAPIReferencePrompt();
	virtual Dictionary get_prompt(const Dictionary &p_arguments) override;
};

// Register all built-in prompts with the server.
void register_all_mcp_prompts(MCPServer *p_server);
