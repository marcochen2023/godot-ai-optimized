/**************************************************************************/
/*  file_watcher.cpp                                                      */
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

#include "file_watcher.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/os.h"

FileWatcher::~FileWatcher() {
	stop();
}

void FileWatcher::add_extension(const String &p_ext) {
	MutexLock lock(mutex);
	if (!watched_extensions.has(p_ext)) {
		watched_extensions.push_back(p_ext);
	}
}

void FileWatcher::start(const String &p_root_path, int p_poll_interval_ms) {
	if (running.is_set()) {
		return;
	}

	root_path = p_root_path;
	poll_interval_ms = p_poll_interval_ms;

	// Default extensions if none set.
	if (watched_extensions.is_empty()) {
		watched_extensions.push_back("gd");
		watched_extensions.push_back("tscn");
		watched_extensions.push_back("tres");
		watched_extensions.push_back("gdshader");
	}

	// Initial scan to populate file times.
	_scan_directory(root_path);

	running.set();
	thread.start(_thread_func, this);
}

void FileWatcher::stop() {
	if (!running.is_set()) {
		return;
	}

	running.clear();
	if (thread.is_started()) {
		thread.wait_to_finish();
	}
}

Vector<FileWatcher::FileChange> FileWatcher::get_changes() {
	MutexLock lock(mutex);
	Vector<FileChange> changes = pending_changes;
	pending_changes.clear();
	return changes;
}

void FileWatcher::_thread_func(void *p_userdata) {
	FileWatcher *self = static_cast<FileWatcher *>(p_userdata);

	while (self->running.is_set()) {
		self->_scan_directory(self->root_path);
		OS::get_singleton()->delay_usec(self->poll_interval_ms * 1000);
	}
}

void FileWatcher::_scan_directory(const String &p_path) {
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
			// Skip hidden dirs and .godot cache.
			if (!item.begins_with(".")) {
				_scan_directory(full_path);
			}
		} else {
			// Check extension.
			String ext = item.get_extension();
			bool watched = false;
			{
				MutexLock lock(mutex);
				watched = watched_extensions.has(ext);
			}

			if (watched) {
				uint64_t mod_time = FileAccess::get_modified_time(full_path);

				MutexLock lock(mutex);
				if (file_times.has(full_path)) {
					uint64_t old_time = file_times[full_path];
					if (mod_time != old_time) {
						FileChange change;
						change.path = full_path;
						change.old_modified_time = old_time;
						change.new_modified_time = mod_time;
						pending_changes.push_back(change);
						file_times[full_path] = mod_time;
					}
				} else {
					file_times[full_path] = mod_time;
				}
			}
		}

		item = da->get_next();
	}
	da->list_dir_end();
}
