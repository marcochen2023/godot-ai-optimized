/**************************************************************************/
/*  gdtest_runner.h                                                       */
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

// Discovers and runs GDScript test files that extend GDTestCase.
// Outputs results as structured JSON for CI/CD and AI consumption.
class GDTestRunner : public Node {
	GDCLASS(GDTestRunner, Node);

	struct TestResult {
		String suite_path;
		String test_name;
		bool passed = false;
		String failure_message;
		String assertion;
		Variant expected;
		Variant actual;
		float duration_ms = 0;
	};

	Vector<TestResult> results;

	void _discover_test_files(const String &p_path, Vector<String> &r_files, bool p_recursive);
	void _run_test_suite(const String &p_path);

protected:
	static void _bind_methods();

public:
	// Run all test_*.gd files found at the given path.
	Error run_tests(const String &p_path, bool p_recursive = true);

	// Get results as a JSON Dictionary.
	Dictionary get_results_json() const;

	GDTestRunner() {}
};
