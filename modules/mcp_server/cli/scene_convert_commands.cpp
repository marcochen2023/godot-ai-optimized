/**************************************************************************/
/*  scene_convert_commands.cpp                                            */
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

#include "scene_convert_commands.h"

#include "../scene_json/scene_json_converter.h"

#include "core/io/structured_output.h"

int SceneConvertCommands::export_scene_json(const String &p_input, const String &p_output) {
	Error err = SceneJSONConverter::tscn_file_to_json_file(p_input, p_output);

	if (err != OK) {
		if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
			Dictionary data;
			data["input"] = p_input;
			data["error"] = itos(err);
			StructuredOutput::get_singleton()->emit_result("export-scene-json", false, data);
		} else {
			print_line("Error: Failed to export scene '" + p_input + "' to JSON. Error: " + itos(err));
		}
		return EXIT_FAILURE;
	}

	if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
		Dictionary data;
		data["input"] = p_input;
		data["output"] = p_output;
		StructuredOutput::get_singleton()->emit_result("export-scene-json", true, data);
	} else {
		print_line("Exported scene '" + p_input + "' to JSON: " + p_output);
	}

	return EXIT_SUCCESS;
}

int SceneConvertCommands::import_scene_json(const String &p_input, const String &p_output) {
	Error err = SceneJSONConverter::json_file_to_tscn_file(p_input, p_output);

	if (err != OK) {
		if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
			Dictionary data;
			data["input"] = p_input;
			data["error"] = itos(err);
			StructuredOutput::get_singleton()->emit_result("import-scene-json", false, data);
		} else {
			print_line("Error: Failed to import JSON '" + p_input + "' to scene. Error: " + itos(err));
		}
		return EXIT_FAILURE;
	}

	if (StructuredOutput::get_singleton() && StructuredOutput::get_singleton()->is_enabled()) {
		Dictionary data;
		data["input"] = p_input;
		data["output"] = p_output;
		StructuredOutput::get_singleton()->emit_result("import-scene-json", true, data);
	} else {
		print_line("Imported JSON '" + p_input + "' to scene: " + p_output);
	}

	return EXIT_SUCCESS;
}
