/**************************************************************************/
/*  gdtest_base.h                                                         */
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

#include "scene/main/node.h"

// Base class for GDScript unit tests. Extend this in GDScript and implement test_ methods.
// Usage in GDScript:
//   extends GDTestCase
//   func test_something():
//       assert_eq(2 + 2, 4, "Math works")
class GDTestCase : public Node {
	GDCLASS(GDTestCase, Node);

public:
	struct Failure {
		String test_name;
		String assertion;
		String message;
		Variant expected;
		Variant actual;
	};

private:
	Vector<Failure> failures;
	String current_test_name;

	void _add_failure(const String &p_assertion, const Variant &p_expected, const Variant &p_actual, const String &p_message);

protected:
	static void _bind_methods();

public:
	// Assertion methods — all available to GDScript.
	void assert_eq(const Variant &p_a, const Variant &p_b, const String &p_message = "");
	void assert_ne(const Variant &p_a, const Variant &p_b, const String &p_message = "");
	void assert_true(bool p_condition, const String &p_message = "");
	void assert_false(bool p_condition, const String &p_message = "");
	void assert_gt(const Variant &p_a, const Variant &p_b, const String &p_message = "");
	void assert_lt(const Variant &p_a, const Variant &p_b, const String &p_message = "");
	void assert_null(const Variant &p_value, const String &p_message = "");
	void assert_not_null(const Variant &p_value, const String &p_message = "");

	// Test state.
	void set_current_test_name(const String &p_name) { current_test_name = p_name; }
	bool has_failures() const { return !failures.is_empty(); }
	Vector<Failure> get_failures() const { return failures; }
	void clear_failures() { failures.clear(); }

	// Helper for async tests — waits N process frames.
	// In GDScript: await process_frames(5)
	void process_frames(int p_count);

	GDTestCase() {}
};
