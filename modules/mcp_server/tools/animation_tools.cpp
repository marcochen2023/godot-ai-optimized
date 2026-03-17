/**************************************************************************/
/*  animation_tools.cpp                                                   */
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

#include "animation_tools.h"

#include "core/io/dir_access.h"
#include "core/io/resource_saver.h"
#include "scene/resources/animation.h"

// --- MCPCreateAnimationTool ---

MCPCreateAnimationTool::MCPCreateAnimationTool() {
	set_name("create_animation");
	set_description("Creates an Animation resource with value tracks and keyframes, and saves it as a .tres file. Use for sprite animations, movement, property tweening, etc.");

	Dictionary props;
	Dictionary path_prop;
	path_prop["type"] = "string";
	path_prop["description"] = "File path to save (e.g. 'res://animations/walk.tres')";
	props["path"] = path_prop;

	Dictionary name_prop;
	name_prop["type"] = "string";
	name_prop["description"] = "Animation name";
	props["name"] = name_prop;

	Dictionary length_prop;
	length_prop["type"] = "number";
	length_prop["description"] = "Animation length in seconds";
	props["length"] = length_prop;

	Dictionary loop_prop;
	loop_prop["type"] = "string";
	loop_prop["description"] = "Loop mode: 'none', 'linear', or 'pingpong' (default: 'none')";
	props["loop_mode"] = loop_prop;

	Dictionary tracks_prop;
	tracks_prop["type"] = "array";
	tracks_prop["description"] = "Array of tracks. Each: {type:'value', node_path:'Sprite2D:frame', keyframes:[{time:0.0, value:0}, ...]}";
	props["tracks"] = tracks_prop;

	Array required;
	required.push_back("path");
	required.push_back("length");
	required.push_back("tracks");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPCreateAnimationTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String path = p_arguments.get("path", "");
	double length = p_arguments.get("length", 1.0);
	String loop_mode_str = p_arguments.get("loop_mode", "none");
	Array tracks = p_arguments.get("tracks", Array());

	Ref<Animation> anim;
	anim.instantiate();
	anim->set_length(length);

	// Set loop mode.
	if (loop_mode_str == "linear") {
		anim->set_loop_mode(Animation::LOOP_LINEAR);
	} else if (loop_mode_str == "pingpong") {
		anim->set_loop_mode(Animation::LOOP_PINGPONG);
	} else {
		anim->set_loop_mode(Animation::LOOP_NONE);
	}

	int track_count = 0;

	for (int i = 0; i < tracks.size(); i++) {
		Dictionary track_data = tracks[i];
		String track_type = track_data.get("type", "value");
		String node_path = track_data.get("node_path", "");
		Array keyframes = track_data.get("keyframes", Array());

		if (node_path.is_empty()) {
			continue;
		}

		Animation::TrackType type = Animation::TYPE_VALUE;
		if (track_type == "bezier") {
			type = Animation::TYPE_BEZIER;
		} else if (track_type == "method") {
			type = Animation::TYPE_METHOD;
		}

		int track_idx = anim->add_track(type);
		anim->track_set_path(track_idx, NodePath(node_path));

		for (int j = 0; j < keyframes.size(); j++) {
			Dictionary kf = keyframes[j];
			double time = kf.get("time", 0.0);
			Variant value = kf.get("value", Variant());

			if (type == Animation::TYPE_VALUE) {
				anim->track_insert_key(track_idx, time, value);
			} else if (type == Animation::TYPE_BEZIER) {
				double val = kf.get("value", 0.0);
				anim->bezier_track_insert_key(track_idx, time, val, Vector2(), Vector2());
			}
		}

		track_count++;
	}

	// Ensure directory exists.
	String dir_path = path.get_base_dir();
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_RESOURCES);
	if (da.is_valid() && !da->dir_exists(dir_path)) {
		da->make_dir_recursive(dir_path);
	}

	Error err = ResourceSaver::save(anim, path);
	if (err != OK) {
		result["error"] = "Failed to save animation: " + itos(err);
		return result;
	}

	result["success"] = true;
	result["path"] = path;
	result["track_count"] = track_count;
	result["length"] = length;
	return result;
}
