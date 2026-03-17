/**************************************************************************/
/*  introspection_tools.cpp                                               */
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

#include "introspection_tools.h"

#include "core/object/class_db.h"

// --- MCPIntrospectClassTool ---

MCPIntrospectClassTool::MCPIntrospectClassTool() {
	set_name("introspect_class");
	set_description("Returns complete API information for a Godot class: properties (with types, hints, ranges), methods (with signatures), signals, enums, and constants. Essential for generating valid code.");

	Dictionary props;
	Dictionary class_name_prop;
	class_name_prop["type"] = "string";
	class_name_prop["description"] = "Godot class name (e.g. 'CharacterBody2D', 'Sprite2D', 'CollisionShape2D')";
	props["class_name"] = class_name_prop;

	Dictionary inherited_prop;
	inherited_prop["type"] = "boolean";
	inherited_prop["description"] = "Include inherited members from parent classes (default: true)";
	props["include_inherited"] = inherited_prop;

	Dictionary category_prop;
	category_prop["type"] = "string";
	category_prop["description"] = "Filter: 'all', 'properties', 'methods', 'signals', 'enums', 'constants' (default: 'all')";
	props["category"] = category_prop;

	Array required;
	required.push_back("class_name");

	set_input_schema(MCPTool::make_object_schema(props, required));
}

Dictionary MCPIntrospectClassTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String class_name = p_arguments.get("class_name", "");
	bool include_inherited = p_arguments.get("include_inherited", true);
	String category = p_arguments.get("category", "all");

	if (!ClassDB::class_exists(class_name)) {
		result["error"] = "Class not found: " + class_name;
		return result;
	}

	result["class_name"] = class_name;
	result["parent_class"] = ClassDB::get_parent_class(class_name);
	result["can_instantiate"] = ClassDB::can_instantiate(class_name);

	// Inheritance chain.
	Array inheritance;
	StringName current = class_name;
	while (current != StringName()) {
		inheritance.push_back(String(current));
		current = ClassDB::get_parent_class(current);
	}
	result["inheritance"] = inheritance;

	// Properties.
	if (category == "all" || category == "properties") {
		Array properties;
		List<PropertyInfo> prop_list;
		ClassDB::get_property_list(class_name, &prop_list, !include_inherited);

		for (const PropertyInfo &pi : prop_list) {
			if (pi.name.is_empty() || pi.name.begins_with("_")) {
				continue;
			}

			Dictionary prop;
			prop["name"] = pi.name;
			prop["type"] = Variant::get_type_name(pi.type);
			prop["type_id"] = (int)pi.type;

			// Usage flags.
			if (pi.usage & PROPERTY_USAGE_EDITOR) {
				prop["editor_visible"] = true;
			}
			if (pi.usage & PROPERTY_USAGE_STORAGE) {
				prop["stored"] = true;
			}

			// Hint information (enum values, ranges, etc.)
			if (pi.hint != PROPERTY_HINT_NONE) {
				prop["hint"] = (int)pi.hint;
				if (!pi.hint_string.is_empty()) {
					prop["hint_string"] = pi.hint_string;

					// Parse enum values for readability.
					if (pi.hint == PROPERTY_HINT_ENUM) {
						Array enum_values;
						Vector<String> parts = pi.hint_string.split(",");
						for (int i = 0; i < parts.size(); i++) {
							enum_values.push_back(parts[i].strip_edges());
						}
						prop["enum_values"] = enum_values;
					}
					// Parse range for numeric types.
					else if (pi.hint == PROPERTY_HINT_RANGE) {
						Vector<String> parts = pi.hint_string.split(",");
						if (parts.size() >= 2) {
							prop["range_min"] = parts[0].strip_edges().to_float();
							prop["range_max"] = parts[1].strip_edges().to_float();
							if (parts.size() >= 3) {
								prop["range_step"] = parts[2].strip_edges().to_float();
							}
						}
					}
				}
			}

			// Class name for object/resource types.
			if (!pi.class_name.is_empty()) {
				prop["class_name"] = String(pi.class_name);
			}

			properties.push_back(prop);
		}
		result["properties"] = properties;
	}

	// Methods.
	if (category == "all" || category == "methods") {
		Array methods;
		List<MethodInfo> method_list;
		ClassDB::get_method_list(class_name, &method_list, !include_inherited);

		for (const MethodInfo &mi : method_list) {
			if (mi.name.begins_with("_")) {
				continue;
			}

			Dictionary method;
			method["name"] = mi.name;
			method["return_type"] = Variant::get_type_name(mi.return_val.type);

			if (!mi.return_val.class_name.is_empty()) {
				method["return_class"] = String(mi.return_val.class_name);
			}

			Array args;
			for (const PropertyInfo &arg : mi.arguments) {
				Dictionary a;
				a["name"] = arg.name;
				a["type"] = Variant::get_type_name(arg.type);
				if (!arg.class_name.is_empty()) {
					a["class_name"] = String(arg.class_name);
				}
				args.push_back(a);
			}
			method["arguments"] = args;

			if (mi.flags & METHOD_FLAG_VIRTUAL) {
				method["virtual"] = true;
			}
			if (mi.flags & METHOD_FLAG_CONST) {
				method["const"] = true;
			}
			if (mi.flags & METHOD_FLAG_STATIC) {
				method["static"] = true;
			}

			methods.push_back(method);
		}
		result["methods"] = methods;
	}

	// Signals.
	if (category == "all" || category == "signals") {
		Array signals;
		List<MethodInfo> signal_list;
		ClassDB::get_signal_list(class_name, &signal_list, !include_inherited);

		for (const MethodInfo &si : signal_list) {
			Dictionary sig;
			sig["name"] = si.name;

			Array args;
			for (const PropertyInfo &arg : si.arguments) {
				Dictionary a;
				a["name"] = arg.name;
				a["type"] = Variant::get_type_name(arg.type);
				args.push_back(a);
			}
			sig["arguments"] = args;
			signals.push_back(sig);
		}
		result["signals"] = signals;
	}

	// Enums.
	if (category == "all" || category == "enums") {
		Dictionary enums;
		List<StringName> enum_list;
		ClassDB::get_enum_list(class_name, &enum_list, !include_inherited);

		for (const StringName &enum_name : enum_list) {
			Array values;
			List<StringName> constant_list;
			ClassDB::get_enum_constants(class_name, enum_name, &constant_list, !include_inherited);

			for (const StringName &constant_name : constant_list) {
				Dictionary val;
				val["name"] = String(constant_name);
				val["value"] = ClassDB::get_integer_constant(class_name, constant_name);
				values.push_back(val);
			}
			enums[String(enum_name)] = values;
		}
		result["enums"] = enums;
	}

	// Integer constants.
	if (category == "all" || category == "constants") {
		Dictionary constants;
		List<String> constant_list;
		ClassDB::get_integer_constant_list(class_name, &constant_list, !include_inherited);

		for (const String &const_name : constant_list) {
			constants[const_name] = ClassDB::get_integer_constant(class_name, const_name);
		}
		result["constants"] = constants;
	}

	return result;
}

// --- MCPListClassesTool ---

MCPListClassesTool::MCPListClassesTool() {
	set_name("list_classes");
	set_description("Lists all registered Godot classes, optionally filtered by parent class and instantiability.");

	Dictionary props;
	Dictionary parent_prop;
	parent_prop["type"] = "string";
	parent_prop["description"] = "Filter to subclasses of this class (e.g. 'Node2D', 'Control', 'Resource')";
	props["parent_class"] = parent_prop;

	Dictionary inst_prop;
	inst_prop["type"] = "boolean";
	inst_prop["description"] = "Only include classes that can be instantiated (default: true)";
	props["instantiable_only"] = inst_prop;

	set_input_schema(MCPTool::make_object_schema(props));
}

Dictionary MCPListClassesTool::execute(const Dictionary &p_arguments) {
	Dictionary result;

	String parent_class = p_arguments.get("parent_class", "");
	bool instantiable_only = p_arguments.get("instantiable_only", true);

	LocalVector<StringName> all_classes;
	ClassDB::get_class_list(all_classes);

	Array classes;
	for (const StringName &cls : all_classes) {
		if (!parent_class.is_empty()) {
			if (!ClassDB::is_parent_class(cls, parent_class) && String(cls) != parent_class) {
				continue;
			}
		}
		if (instantiable_only && !ClassDB::can_instantiate(cls)) {
			continue;
		}
		classes.push_back(String(cls));
	}

	// Sort alphabetically.
	classes.sort();

	result["classes"] = classes;
	result["count"] = classes.size();
	if (!parent_class.is_empty()) {
		result["parent_filter"] = parent_class;
	}
	return result;
}
