/**************************************************************************/
/*  gdscript_linter.cpp                                                   */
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

#include "gdscript_linter.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"

#ifdef MODULE_GDSCRIPT_ENABLED
#include "modules/gdscript/gdscript_analyzer.h"
#include "modules/gdscript/gdscript_parser.h"
#endif

String GDScriptLinter::rule_to_string(Rule p_rule) {
	switch (p_rule) {
		case UNTYPED_DECLARATION:
			return "UNTYPED_DECLARATION";
		case UNUSED_VARIABLE:
			return "UNUSED_VARIABLE";
		case MISSING_RETURN_TYPE:
			return "MISSING_RETURN_TYPE";
		case SHADOWED_VARIABLE:
			return "SHADOWED_VARIABLE";
		case MISSING_DOCSTRING:
			return "MISSING_DOCSTRING";
		case SIGNAL_NAMING:
			return "SIGNAL_NAMING";
		case NODE_PATH_LITERAL:
			return "NODE_PATH_LITERAL";
		default:
			return "UNKNOWN";
	}
}

void GDScriptLinter::_discover_scripts(const String &p_path, Vector<String> &r_files) {
	Ref<DirAccess> da = DirAccess::open(p_path);
	if (da.is_null()) {
		if (p_path.ends_with(".gd")) {
			r_files.push_back(p_path);
		}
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
			if (!item.begins_with(".")) {
				_discover_scripts(full_path, r_files);
			}
		} else if (item.ends_with(".gd")) {
			r_files.push_back(full_path);
		}

		item = da->get_next();
	}
	da->list_dir_end();
}

#ifdef MODULE_GDSCRIPT_ENABLED

void GDScriptLinter::_lint_variable(const GDScriptParser::VariableNode *p_var, const String &p_path, Vector<LintIssue> &r_issues) {
	if (!p_var || !p_var->identifier) {
		return;
	}

	// Check for untyped declaration.
	if (p_var->datatype_specifier == nullptr && p_var->infer_datatype == false) {
		LintIssue issue;
		issue.rule = UNTYPED_DECLARATION;
		issue.rule_name = rule_to_string(UNTYPED_DECLARATION);
		issue.message = "Variable '" + p_var->identifier->name + "' has no type annotation.";
		issue.line = p_var->start_line;
		issue.column = p_var->start_column;
		issue.severity = "warning";
		r_issues.push_back(issue);
	}
}

void GDScriptLinter::_lint_function(const GDScriptParser::FunctionNode *p_func, const String &p_path, Vector<LintIssue> &r_issues) {
	if (!p_func || !p_func->identifier) {
		return;
	}

	// Check for missing return type.
	if (p_func->return_type == nullptr) {
		LintIssue issue;
		issue.rule = MISSING_RETURN_TYPE;
		issue.rule_name = rule_to_string(MISSING_RETURN_TYPE);
		issue.message = "Function '" + p_func->identifier->name + "' has no return type annotation.";
		issue.line = p_func->start_line;
		issue.column = p_func->start_column;
		issue.severity = "warning";
		r_issues.push_back(issue);
	}

	// Check for untyped parameters.
	for (int i = 0; i < p_func->parameters.size(); i++) {
		const GDScriptParser::ParameterNode *param = p_func->parameters[i];
		if (param && param->datatype_specifier == nullptr && param->infer_datatype == false) {
			LintIssue issue;
			issue.rule = UNTYPED_DECLARATION;
			issue.rule_name = rule_to_string(UNTYPED_DECLARATION);
			issue.message = "Parameter '" + param->identifier->name + "' in function '" + p_func->identifier->name + "' has no type annotation.";
			issue.line = param->start_line;
			issue.column = param->start_column;
			issue.severity = "warning";
			r_issues.push_back(issue);
		}
	}
}

void GDScriptLinter::_lint_signal(const GDScriptParser::SignalNode *p_signal, const String &p_path, Vector<LintIssue> &r_issues) {
	if (!p_signal || !p_signal->identifier) {
		return;
	}

	// Check signal naming: should be snake_case.
	String name = p_signal->identifier->name;
	bool has_upper = false;
	for (int i = 0; i < name.length(); i++) {
		if (name[i] >= 'A' && name[i] <= 'Z') {
			has_upper = true;
			break;
		}
	}

	if (has_upper) {
		LintIssue issue;
		issue.rule = SIGNAL_NAMING;
		issue.rule_name = rule_to_string(SIGNAL_NAMING);
		issue.message = "Signal '" + name + "' should use snake_case naming.";
		issue.line = p_signal->start_line;
		issue.column = p_signal->start_column;
		issue.severity = "warning";
		r_issues.push_back(issue);
	}
}

void GDScriptLinter::_lint_class(const GDScriptParser::ClassNode *p_class, const String &p_path, Vector<LintIssue> &r_issues) {
	if (!p_class) {
		return;
	}

	for (int i = 0; i < p_class->members.size(); i++) {
		const GDScriptParser::ClassNode::Member &member = p_class->members[i];

		switch (member.type) {
			case GDScriptParser::ClassNode::Member::FUNCTION: {
				_lint_function(member.function, p_path, r_issues);
			} break;
			case GDScriptParser::ClassNode::Member::VARIABLE: {
				_lint_variable(member.variable, p_path, r_issues);
			} break;
			case GDScriptParser::ClassNode::Member::SIGNAL: {
				_lint_signal(member.signal, p_path, r_issues);
			} break;
			case GDScriptParser::ClassNode::Member::CLASS: {
				_lint_class(member.m_class, p_path, r_issues);
			} break;
			default:
				break;
		}
	}
}

#endif // MODULE_GDSCRIPT_ENABLED

Dictionary GDScriptLinter::lint_file(const String &p_path) {
	Dictionary result;
	result["path"] = p_path;

#ifdef MODULE_GDSCRIPT_ENABLED
	Ref<FileAccess> fa = FileAccess::open(p_path, FileAccess::READ);
	if (fa.is_null()) {
		result["status"] = "error";
		result["message"] = "Cannot open file: " + p_path;
		return result;
	}

	String source = fa->get_as_utf8_string();
	fa.unref();

	GDScriptParser parser;
	Error err = parser.parse(source, p_path, false, true);

	if (err != OK) {
		// Can't lint if parsing fails — report parse errors instead.
		result["status"] = "parse_error";
		Array errors;
		for (const GDScriptParser::ParserError &pe : parser.get_errors()) {
			Dictionary e;
			e["line"] = pe.start_line;
			e["column"] = pe.start_column;
			e["message"] = pe.message;
			errors.push_back(e);
		}
		result["errors"] = errors;
		return result;
	}

	Vector<LintIssue> issues;
	const GDScriptParser::ClassNode *root = parser.get_tree();
	_lint_class(root, p_path, issues);

	Array issues_arr;
	for (const LintIssue &issue : issues) {
		Dictionary d;
		d["rule"] = issue.rule_name;
		d["message"] = issue.message;
		d["line"] = issue.line;
		d["column"] = issue.column;
		d["severity"] = issue.severity;
		issues_arr.push_back(d);
	}

	result["status"] = issues.is_empty() ? "clean" : "issues_found";
	result["issues"] = issues_arr;
	result["issue_count"] = issues.size();

#else
	result["status"] = "error";
	result["message"] = "GDScript module not enabled";
#endif

	return result;
}

Dictionary GDScriptLinter::lint(const String &p_path) {
	Vector<String> scripts;
	_discover_scripts(p_path, scripts);

	int total_files = 0;
	int clean_files = 0;
	int total_issues = 0;

	Array files;

	for (const String &script_path : scripts) {
		Dictionary file_result = lint_file(script_path);
		files.push_back(file_result);
		total_files++;

		String status = file_result.get("status", "error");
		if (status == "clean") {
			clean_files++;
		}

		int issue_count = file_result.get("issue_count", 0);
		total_issues += issue_count;
	}

	Dictionary output;
	output["files"] = files;

	Dictionary summary;
	summary["total_files"] = total_files;
	summary["clean_files"] = clean_files;
	summary["files_with_issues"] = total_files - clean_files;
	summary["total_issues"] = total_issues;
	output["summary"] = summary;

	return output;
}
