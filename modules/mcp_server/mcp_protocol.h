/**************************************************************************/
/*  mcp_protocol.h                                                        */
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
#include "core/string/ustring.h"

// MCP Protocol constants and helpers.
// Based on the Model Context Protocol specification.

class MCPProtocol {
public:
	static constexpr const char *PROTOCOL_VERSION = "2024-11-05";
	static constexpr const char *SERVER_NAME = "godot-mcp";
	static constexpr const char *SERVER_VERSION = "1.0.0";

	// JSON-RPC 2.0 error codes.
	static constexpr int PARSE_ERROR = -32700;
	static constexpr int INVALID_REQUEST = -32600;
	static constexpr int METHOD_NOT_FOUND = -32601;
	static constexpr int INVALID_PARAMS = -32602;
	static constexpr int INTERNAL_ERROR = -32603;

	// Build the MCP initialize response.
	static Dictionary make_initialize_result() {
		Dictionary result;
		result["protocolVersion"] = PROTOCOL_VERSION;

		Dictionary server_info;
		server_info["name"] = SERVER_NAME;
		server_info["version"] = SERVER_VERSION;
		result["serverInfo"] = server_info;

		Dictionary capabilities;

		Dictionary tools_cap;
		tools_cap["listChanged"] = false;
		capabilities["tools"] = tools_cap;

		Dictionary resources_cap;
		resources_cap["subscribe"] = false;
		resources_cap["listChanged"] = false;
		capabilities["resources"] = resources_cap;

		Dictionary prompts_cap;
		prompts_cap["listChanged"] = false;
		capabilities["prompts"] = prompts_cap;

		result["capabilities"] = capabilities;
		return result;
	}

	// Build a JSON-RPC 2.0 response.
	static Dictionary make_response(const Variant &p_id, const Variant &p_result) {
		Dictionary response;
		response["jsonrpc"] = "2.0";
		response["id"] = p_id;
		response["result"] = p_result;
		return response;
	}

	// Build a JSON-RPC 2.0 error response.
	static Dictionary make_error_response(const Variant &p_id, int p_code, const String &p_message) {
		Dictionary error;
		error["code"] = p_code;
		error["message"] = p_message;

		Dictionary response;
		response["jsonrpc"] = "2.0";
		response["id"] = p_id;
		response["error"] = error;
		return response;
	}

	// Build a JSON-RPC 2.0 notification (no id).
	static Dictionary make_notification(const String &p_method, const Variant &p_params) {
		Dictionary notification;
		notification["jsonrpc"] = "2.0";
		notification["method"] = p_method;
		notification["params"] = p_params;
		return notification;
	}

	// Build an MCP tool description for tools/list.
	static Dictionary make_tool_description(const String &p_name, const String &p_description, const Dictionary &p_input_schema) {
		Dictionary tool;
		tool["name"] = p_name;
		tool["description"] = p_description;
		tool["inputSchema"] = p_input_schema;
		return tool;
	}

	// Build a tools/list result from an array of tool descriptions.
	static Dictionary make_tools_list_result(const Array &p_tools) {
		Dictionary result;
		result["tools"] = p_tools;
		return result;
	}

	// Build a tools/call result with text content.
	static Dictionary make_tool_result(const Array &p_content, bool p_is_error = false) {
		Dictionary result;
		result["content"] = p_content;
		result["isError"] = p_is_error;
		return result;
	}

	// Build a text content block for tool results.
	static Dictionary make_text_content(const String &p_text) {
		Dictionary content;
		content["type"] = "text";
		content["text"] = p_text;
		return content;
	}
};
