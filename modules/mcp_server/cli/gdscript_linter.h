/**************************************************************************/
/*  gdscript_linter.h                                                     */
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

#include "core/string/ustring.h"
#include "core/variant/dictionary.h"

#ifdef MODULE_GDSCRIPT_ENABLED
#include "modules/gdscript/gdscript_parser.h"
#endif

// AST-walking linter for GDScript with configurable rules.
class GDScriptLinter {
public:
	enum Rule {
		UNTYPED_DECLARATION,
		UNUSED_VARIABLE,
		MISSING_RETURN_TYPE,
		SHADOWED_VARIABLE,
		MISSING_DOCSTRING,
		SIGNAL_NAMING,
		NODE_PATH_LITERAL,
		MAX_RULE
	};

	struct LintIssue {
		Rule rule;
		String rule_name;
		String message;
		int line = 0;
		int column = 0;
		String severity; // "warning" or "info"
	};

	// Lint all .gd files under the given path.
	static Dictionary lint(const String &p_path);

	// Lint a single file.
	static Dictionary lint_file(const String &p_path);

	static String rule_to_string(Rule p_rule);

private:
	static void _discover_scripts(const String &p_path, Vector<String> &r_files);

#ifdef MODULE_GDSCRIPT_ENABLED
	static void _lint_class(const GDScriptParser::ClassNode *p_class, const String &p_path, Vector<LintIssue> &r_issues);
	static void _lint_function(const GDScriptParser::FunctionNode *p_func, const String &p_path, Vector<LintIssue> &r_issues);
	static void _lint_variable(const GDScriptParser::VariableNode *p_var, const String &p_path, Vector<LintIssue> &r_issues);
	static void _lint_signal(const GDScriptParser::SignalNode *p_signal, const String &p_path, Vector<LintIssue> &r_issues);
#endif
};
