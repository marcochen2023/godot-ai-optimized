/**************************************************************************/
/*  gdtest_base.cpp                                                       */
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

#include "gdtest_base.h"

#include "core/object/class_db.h"
#include "scene/main/scene_tree.h"

void GDTestCase::_bind_methods() {
	ClassDB::bind_method(D_METHOD("assert_eq", "a", "b", "message"), &GDTestCase::assert_eq, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("assert_ne", "a", "b", "message"), &GDTestCase::assert_ne, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("assert_true", "condition", "message"), &GDTestCase::assert_true, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("assert_false", "condition", "message"), &GDTestCase::assert_false, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("assert_gt", "a", "b", "message"), &GDTestCase::assert_gt, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("assert_lt", "a", "b", "message"), &GDTestCase::assert_lt, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("assert_null", "value", "message"), &GDTestCase::assert_null, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("assert_not_null", "value", "message"), &GDTestCase::assert_not_null, DEFVAL(""));
	ClassDB::bind_method(D_METHOD("process_frames", "count"), &GDTestCase::process_frames);
}

void GDTestCase::_add_failure(const String &p_assertion, const Variant &p_expected, const Variant &p_actual, const String &p_message) {
	Failure failure;
	failure.test_name = current_test_name;
	failure.assertion = p_assertion;
	failure.expected = p_expected;
	failure.actual = p_actual;
	failure.message = p_message.is_empty() ? p_assertion + " failed" : p_message;
	failures.push_back(failure);
}

void GDTestCase::assert_eq(const Variant &p_a, const Variant &p_b, const String &p_message) {
	if (!Variant::evaluate(Variant::OP_EQUAL, p_a, p_b)) {
		_add_failure("assert_eq", p_b, p_a, p_message);
	}
}

void GDTestCase::assert_ne(const Variant &p_a, const Variant &p_b, const String &p_message) {
	if (!Variant::evaluate(Variant::OP_NOT_EQUAL, p_a, p_b)) {
		_add_failure("assert_ne", p_b, p_a, p_message);
	}
}

void GDTestCase::assert_true(bool p_condition, const String &p_message) {
	if (!p_condition) {
		_add_failure("assert_true", true, false, p_message);
	}
}

void GDTestCase::assert_false(bool p_condition, const String &p_message) {
	if (p_condition) {
		_add_failure("assert_false", false, true, p_message);
	}
}

void GDTestCase::assert_gt(const Variant &p_a, const Variant &p_b, const String &p_message) {
	if (!Variant::evaluate(Variant::OP_GREATER, p_a, p_b)) {
		_add_failure("assert_gt", p_b, p_a, p_message);
	}
}

void GDTestCase::assert_lt(const Variant &p_a, const Variant &p_b, const String &p_message) {
	if (!Variant::evaluate(Variant::OP_LESS, p_a, p_b)) {
		_add_failure("assert_lt", p_b, p_a, p_message);
	}
}

void GDTestCase::assert_null(const Variant &p_value, const String &p_message) {
	if (p_value.get_type() != Variant::NIL) {
		_add_failure("assert_null", Variant(), p_value, p_message);
	}
}

void GDTestCase::assert_not_null(const Variant &p_value, const String &p_message) {
	if (p_value.get_type() == Variant::NIL) {
		_add_failure("assert_not_null", "non-null", Variant(), p_message);
	}
}

void GDTestCase::process_frames(int p_count) {
	// This is meant to be called with await in GDScript:
	//   await process_frames(5)
	// The actual frame processing happens through the SceneTree's process loop.
	// This function is a stub — the GDScript await mechanism handles the frame waiting
	// through signals. Users should use:
	//   for i in range(count):
	//       await get_tree().process_frame
}
