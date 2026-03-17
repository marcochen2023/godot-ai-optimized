/**************************************************************************/
/*  scene_json_converter.h                                                */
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

#include "core/variant/dictionary.h"
#include "scene/resources/packed_scene.h"

// Bidirectional .tscn / .tres <-> JSON conversion.
// Uses SceneState's public API to enumerate nodes, properties, and connections.
class SceneJSONConverter {
public:
	// Convert a PackedScene to a JSON Dictionary.
	static Dictionary scene_to_json(const Ref<PackedScene> &p_scene);

	// Convert a JSON Dictionary back to a PackedScene.
	// Note: reconstruction uses node instantiation and property setting.
	static Ref<PackedScene> json_to_scene(const Dictionary &p_json);

	// File-level conversion helpers for CLI.
	static Error tscn_file_to_json_file(const String &p_input, const String &p_output);
	static Error json_file_to_tscn_file(const String &p_input, const String &p_output);

private:
	static Dictionary _node_to_json(const Ref<SceneState> &p_state, int p_idx);
	static Dictionary _connection_to_json(const Ref<SceneState> &p_state, int p_idx);
};
