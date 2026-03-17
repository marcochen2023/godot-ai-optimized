/**************************************************************************/
/*  gdtest_runner.cpp                                                     */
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

#include "gdtest_runner.h"

#include "gdtest_base.h"

#include "core/io/dir_access.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/object/class_db.h"
#include "core/object/script_language.h"
#include "core/os/time.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"

void GDTestRunner::_bind_methods() {
	ClassDB::bind_method(D_METHOD("run_tests", "path", "recursive"), &GDTestRunner::run_tests, DEFVAL(true));
	ClassDB::bind_method(D_METHOD("get_results_json"), &GDTestRunner::get_results_json);
}

void GDTestRunner::_discover_test_files(const String &p_path, Vector<String> &r_files, bool p_recursive) {
	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		return;
	}

	da->list_dir_begin();
	String item = da->get_next();
	while (!item.is_empty()) {
		if (item == "." || item == "..") {
			item = da->get_next();
			continue;
		}

		String full_path = p_path.path_join(item);

		if (da->current_is_dir()) {
			if (p_recursive) {
				_discover_test_files(full_path, r_files, true);
			}
		} else if (item.begins_with("test_") && item.ends_with(".gd")) {
			r_files.push_back(full_path);
		}

		item = da->get_next();
	}
	da->list_dir_end();
}

void GDTestRunner::_run_test_suite(const String &p_path) {
	Ref<Script> script = ResourceLoader::load(p_path, "Script");
	if (script.is_null()) {
		TestResult r;
		r.suite_path = p_path;
		r.test_name = "<load>";
		r.passed = false;
		r.failure_message = "Failed to load test script: " + p_path;
		results.push_back(r);
		return;
	}

	// Instantiate the test script.
	Object *obj = ClassDB::instantiate(script->get_instance_base_type());
	if (!obj) {
		TestResult r;
		r.suite_path = p_path;
		r.test_name = "<instantiate>";
		r.passed = false;
		r.failure_message = "Failed to instantiate base type for: " + p_path;
		results.push_back(r);
		return;
	}

	Node *test_node = Object::cast_to<Node>(obj);
	if (!test_node) {
		memdelete(obj);
		TestResult r;
		r.suite_path = p_path;
		r.test_name = "<type_check>";
		r.passed = false;
		r.failure_message = "Test script base type is not a Node: " + p_path;
		results.push_back(r);
		return;
	}

	// Attach script.
	test_node->set_script(script);

	// Add to scene tree temporarily.
	SceneTree *tree = SceneTree::get_singleton();
	if (tree && tree->get_root()) {
		tree->get_root()->add_child(test_node);
	}

	GDTestCase *test_case = Object::cast_to<GDTestCase>(test_node);

	// Discover test methods.
	List<MethodInfo> methods;
	script->get_script_method_list(&methods);

	for (const MethodInfo &mi : methods) {
		if (!mi.name.begins_with("test_")) {
			continue;
		}

		// Clear failures for each test.
		if (test_case) {
			test_case->clear_failures();
			test_case->set_current_test_name(mi.name);
		}

		uint64_t start_time = Time::get_singleton()->get_ticks_usec();

		// Call the test method.
		Callable::CallError call_error;
		test_node->callp(mi.name, nullptr, 0, call_error);

		uint64_t end_time = Time::get_singleton()->get_ticks_usec();
		float duration_ms = (float)(end_time - start_time) / 1000.0f;

		TestResult r;
		r.suite_path = p_path;
		r.test_name = mi.name;
		r.duration_ms = duration_ms;

		if (call_error.error != Callable::CallError::CALL_OK) {
			r.passed = false;
			r.failure_message = "Call error in test method: " + mi.name;
		} else if (test_case && test_case->has_failures()) {
			r.passed = false;
			Vector<GDTestCase::Failure> failures = test_case->get_failures();
			if (!failures.is_empty()) {
				r.failure_message = failures[0].message;
				r.assertion = failures[0].assertion;
				r.expected = failures[0].expected;
				r.actual = failures[0].actual;
			}
		} else {
			r.passed = true;
		}

		results.push_back(r);
	}

	// Clean up.
	if (test_node->is_inside_tree()) {
		test_node->get_parent()->remove_child(test_node);
	}
	memdelete(test_node);
}

Error GDTestRunner::run_tests(const String &p_path, bool p_recursive) {
	results.clear();

	Vector<String> test_files;
	_discover_test_files(p_path, test_files, p_recursive);

	if (test_files.is_empty()) {
		return ERR_FILE_NOT_FOUND;
	}

	for (const String &file : test_files) {
		_run_test_suite(file);
	}

	return OK;
}

Dictionary GDTestRunner::get_results_json() const {
	Dictionary output;

	int total = 0;
	int passed = 0;
	int failed = 0;

	// Group by suite.
	HashMap<String, Array> suites;

	for (const TestResult &r : results) {
		total++;
		if (r.passed) {
			passed++;
		} else {
			failed++;
		}

		Dictionary test_json;
		test_json["test"] = r.test_name;
		test_json["status"] = r.passed ? "passed" : "failed";
		test_json["duration_ms"] = r.duration_ms;

		if (!r.passed) {
			if (!r.assertion.is_empty()) {
				test_json["assertion"] = r.assertion;
			}
			if (r.expected.get_type() != Variant::NIL) {
				test_json["expected"] = JSON::from_native(r.expected);
			}
			if (r.actual.get_type() != Variant::NIL) {
				test_json["actual"] = JSON::from_native(r.actual);
			}
			test_json["message"] = r.failure_message;
		}

		if (!suites.has(r.suite_path)) {
			suites[r.suite_path] = Array();
		}
		suites[r.suite_path].push_back(test_json);
	}

	Array suite_results;
	for (const KeyValue<String, Array> &E : suites) {
		Dictionary suite_json;
		suite_json["test_suite"] = E.key;
		suite_json["results"] = E.value;
		suite_results.push_back(suite_json);
	}

	output["suites"] = suite_results;

	Dictionary summary;
	summary["total"] = total;
	summary["passed"] = passed;
	summary["failed"] = failed;
	summary["skipped"] = 0;
	output["summary"] = summary;

	return output;
}
