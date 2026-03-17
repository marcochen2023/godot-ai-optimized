/**************************************************************************/
/*  file_watcher.h                                                        */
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

#include "core/os/mutex.h"
#include "core/templates/safe_refcount.h"
#include "core/os/thread.h"
#include "core/string/ustring.h"
#include "core/templates/hash_map.h"
#include "core/templates/vector.h"

// Polls file modification times in a background thread.
// Reports changed files for hot-reload processing.
class FileWatcher {
public:
	struct FileChange {
		String path;
		uint64_t old_modified_time = 0;
		uint64_t new_modified_time = 0;
	};

	void start(const String &p_root_path, int p_poll_interval_ms = 500);
	void stop();

	// Get and clear the list of changed files since last call.
	Vector<FileChange> get_changes();

	// Add a file extension to watch (e.g., "gd", "tscn", "tres").
	void add_extension(const String &p_ext);

	bool is_running() const { return running.is_set(); }

	~FileWatcher();

private:
	Thread thread;
	SafeFlag running;
	int poll_interval_ms = 500;
	String root_path;

	Mutex mutex;
	HashMap<String, uint64_t> file_times;
	Vector<FileChange> pending_changes;
	Vector<String> watched_extensions;

	static void _thread_func(void *p_userdata);
	void _scan_directory(const String &p_path);
};
