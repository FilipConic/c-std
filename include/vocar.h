#ifndef _VOCAR_H_
#define _VOCAR_H_

#define VOCAR_IMPLEMENTATION

#ifdef VOCAR_IMPLEMENTATION
#ifndef TRIBULIB_IMPLEMENTATION
#define TRIBULIB_IMPLEMENTATION
#endif // TRIBULIB_IMPLEMENTATION

#ifndef CYLIBX_IMPLEMENTATION
#define CYLIBX_IMPLEMENTATION
#endif // CYLIBX_IMPLEMENTATION

#ifndef NUNTI_IMPLEMENTATION
#define NUNTI_IMPLEMENTATION
#endif // NUNTI_IMPLEMENTATION
#endif // VOCAR_IMPLEMENTATION

#include "cylibx.h"
#include "tribulib.h"

typedef struct _Path {
	String path;	
	enum {
		PATH_TO_NOTHING = 0,
		PATH_TO_FILE,
		PATH_TO_DIR,
	} type;
	bool is_absolute;
	bool exists;
} Path;

Path path_from_n(IAllocator* allocator, const char* cstr, int len);
#define path_from(allocator, cstr) path_from_n(allocator, cstr, strlen(cstr))
#define path_from_str(allocator, str) path_from_n(allocator, (str)->data, (str)->length)
bool path_mv_n(Path* path, const char* cstr, int len);
#define path_mv(path, cstr) path_mv_n(path, cstr, strlen(cstr))
#define path_mv_str(path, str) path_mv_n(path, (str)->data, (str)->length)
Path env_path_from_n(IAllocator* allocator, const char* cstr, int len);
#define env_path_from(allocator, cstr) env_path_from_n(allocator, cstr, strlen(cstr))
#define env_path_from_str(allocator, str) env_path_from_n(allocator, (str)->data, (str)->length)
bool _path_mkdir(const char* file, int line, Path* path, const char* dir_name);
#define path_mkdir(path, dir_name) _path_mkdir(__FILE__, __LINE__, path, dir_name)
bool _path_mkdir_p(const char* file, int line, Path* path, const char* dir_name);
#define path_mkdir_p(path, dir_name) _path_mkdir_p(__FILE__, __LINE__, path, dir_name)
bool _path_rm(const char* file, int line, Path* path, bool force);
#define path_rm(path) _path_rm(__FILE__, __LINE__, path, false)
#define path_rm_f(path) _path_rm(__FILE__, __LINE__, path, true)
void path_deinit(Path* path);
void path_debug(Path* path);

typedef struct _CMD {
	Path command;
	char** arguments;
	bool valid;
} CMD;

CMD _cmd_from(IAllocator* allocator, const char* command, ...);
#define cmd_from(allocator, ...) _cmd_from(allocator, __VA_ARGS__, NULL)
CMD cmd_from_l(IAllocator* allocator, const char* command, const char* arguments[]);
int _cmd_execute(CMD* cmd, const char* file, int line);
#define cmd_execute(cmd) _cmd_execute(cmd, __FILE__, __LINE__)
void cmd_deinit(CMD* cmd);
void _cmd_rebuild_self(const char* file, int line, int argc, char** argv, const char* out_path, ...);
#define cmd_rebuild_self(argc, argv, ...) _cmd_rebuild_self(__FILE__, __LINE__, argc, argv, __VA_ARGS__, NULL)

#ifdef VOCAR_IMPLEMENTATION

#include <dirent.h>
#include <errno.h>
#include <stdarg.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <string.h>

#include "nunti.h"

static ArenaAllocator _vocar_temp_arena = { 0 };

int _path_parse_next_dir(SView view) {
	if (view.length > 0 && view.data[0] == '/') {
		return 1;
	}

	int n = 0;
	while (view.length > n) {
		if (view.data[n] == '/') {
			return n + 1;
		}
		++n;
	}

	return n;
}
void _path_move_back_temp(char* arr) {
	// it should never change its size on append because it can only get smaller not bigger do to reserving before usage
	char* temp = arr;
	switch (arr_len(arr)) {
		case 0: {
			arr_append_many_n(&arr, (char*){ "../" }, 3);
			assert(temp == arr);
		} break;
		case 1: assert(arr[0] == '/'); return;
		case 2: {
			if (sv_eq(sv_from("./"), (SView){ .data = arr, .length = 2, })) {
				arr_clear(arr);
				arr_append_many_n(&arr, (char*){ "../" }, 3);
				assert(temp == arr);
			} else {
				arr[0] = '.';
				assert(arr[1] == '/');
			}
		} break;
		case 3: {
			if (sv_eq(sv_from("../"), (SView){ .data = arr, .length = 3, })) {
				arr_append_many_n(&arr, (char*){ "../" }, 3);
				assert(temp == arr);
			} else {
				arr_clear(arr);
				arr_append_many_n(&arr, (char*){ "./" }, 2);
				assert(temp == arr);
			}
		} break;
		default: {
			int n = arr_len(arr) - 2;
			while (n >= 0) {
				if (arr[n] == '/') { break; }
				--n;
			}
			int len = arr_len(arr);
			arr_remove_range(arr, n + 1, len);
		} break;
	}
}
Path path_from_n(IAllocator* allocator, const char* cstr, int len) {
	SView view = {
		.data = (void*)cstr,
		.length = len
	};

	IAllocator temp = arena_allocator(&_vocar_temp_arena);

	struct stat st = { 0 };

	char* temp_path = NULL;
	arr_reserve_a(&temp_path, &temp, len + 2);

	bool is_absolute = false;
	if (view.length > 0 && view.data[0] == '/') {
		arr_append(&temp_path, (char){ '/' });
		is_absolute = true;
		++view.data;
		--view.length;
	}

	Path path = { 
		.is_absolute = is_absolute,
	};
	while (view.length > 0) {
		int n = _path_parse_next_dir(view);
		if (view.length != n) {
			if (n == 2 && sv_eq(sv_from("./"), sv_head(view, 2))) {
				view.length -= 2;
				view.data += 2;
				continue;
			}
			if (n == 3 && sv_eq(sv_from("../"), sv_head(view, 3))) {
				_path_move_back_temp(temp_path);
				view.length -= 3;
				view.data += 3;
				continue;
			}
			arr_append_many_n(&temp_path, view.data, n);

			int ret = stat(temp_path, &st);
			if (ret != 0 || !S_ISDIR(st.st_mode)) { goto fail; }

			view.length -= n;
			view.data += n;
		} else {
			// expect for file or ending directory
			if (n == 1 && view.data[0] == '.') {
				if (arr_len(temp_path) == 0) {
					arr_append(&temp_path, (char){ '.' });
				}
				break;
			}
			if (n == 2) {
				SView temp2 = sv_head(view, 2);
				if (sv_eq(sv_from("./"), temp2)) {
					if (arr_len(temp_path) == 0) {
						arr_append(&temp_path, (char){ '.' });
					}
					break;
				} else if (sv_eq(sv_from(".."), temp2)) {
					if (arr_len(temp_path) == 0) {
						arr_append_many_n(&temp_path, (char[]){ ".." }, 2);
					} else {
						_path_move_back_temp(temp_path);
					}
					break;
				}
			}
			if (n == 3 && sv_eq(sv_from("../"), sv_head(view, 3))) {
				if (arr_len(temp_path) == 0) {
					arr_append_many_n(&temp_path, (char[]){ ".." }, 2);
				} else {
					_path_move_back_temp(temp_path);
				}
				break;
			}
			arr_append_many_n(&temp_path, view.data, n);
			view.data += n;
			view.length -= n;
		}
	}

	int ret = stat(temp_path, &st);
	if (ret != 0) { goto fail; }
	if (S_ISDIR(st.st_mode)) {
		if (temp_path[arr_len(temp_path) - 1] != '/') {
			arr_append(&temp_path, (char){ '/' });
		}
		path.type = PATH_TO_DIR;
	} else if (S_ISREG(st.st_mode)) {
		path.type = PATH_TO_FILE;
	} else {
		assert(0 && "unsupported symlinks and similar currently");
	}
	
	path.path = str_from_n(allocator, temp_path, arr_len(temp_path));
	path.exists = true;

	arena_clear(&_vocar_temp_arena);
	return path;

fail:
	arena_clear(&_vocar_temp_arena);
	return (Path) { 0 };
}
bool path_mv_n(Path* path, const char* cstr, int len) {
	if (!path->exists) { return false; }

	IAllocator temp = arena_allocator(&_vocar_temp_arena);

	char* temp_path = NULL;
	arr_reserve_a(&temp_path, &temp, path->path.length + len);
	arr_append_many_n(&temp_path, path->path.data, path->path.length);

	SView view = {
		.data = (void*)cstr,
		.length = len,
	};
	bool update = false;
	if (len == 1 && view.data[0] == '.') { goto end; }
	if (len == 2) {
		SView temp2 = sv_head(view, 2);
		if (sv_eq(sv_from("./"), temp2)) {
			goto end;
		} else if (sv_eq(sv_from(".."), temp2)) {
			_path_move_back_temp(temp_path);
			update = true;
			goto end;
		}
	}
	if (len == 3 && sv_eq(sv_from("../"), sv_head(view, 3))) {
		_path_move_back_temp(temp_path);
		update = true;
		goto end;
	}
	arr_append_many_n(&temp_path, view.data, len);

	struct stat st = { 0 };
	int ret = stat(temp_path, &st);
	if (ret != 0) { goto fail; }
	if (S_ISDIR(st.st_mode)) {
		if (temp_path[arr_len(temp_path) - 1] != '/') {
			arr_append(&temp_path, (char){ '/' });
		}
		path->type = PATH_TO_DIR;
	} else if (S_ISREG(st.st_mode)) {
		path->type = PATH_TO_FILE;
	} else {
		assert(0 && "unsupported symlinks and similar currently");
	}
	update = true;

end:
	if (update) {
		IAllocator* allocator = path->path.allocator;
		str_deinit(&path->path);
		arr_append(&temp_path, (char){ '\0' });
		path->path = str_from_n(allocator, temp_path, strlen(temp_path));
	}
	arena_clear(&_vocar_temp_arena);
	return true;

fail:
	arena_clear(&_vocar_temp_arena);
	return false;
}
Path env_path_from_n(IAllocator* allocator, const char* cstr, int len) {
	for (int i = 0; i < len; ++i) {
		if (cstr[i] == '/') {
			// TODO: support environment paths that go through /
			return (Path) { 0 };
		}
	}

	const char* path_env = getenv("PATH");
	SView view = {
		.data = (void*)path_env,
		.length = strlen(path_env),
	};

	IAllocator temp = arena_allocator(&_vocar_temp_arena);

	char* temp_path = NULL;
	arr_set_allocator(&temp_path, &temp);

	struct stat st = { 0 };
	
	int n = 0;
	while (view.length > 0) {
		if (view.data[n] == ':') {
			SView a = sv_head(view, n);
			arr_append_many_n(&temp_path, a.data, a.length);
			if (temp_path[arr_len(temp_path) - 1] != '/') {
				arr_append(&temp_path, (char){ '/' });
			}
			arr_append_many_n(&temp_path, cstr, len);
			arr_append(&temp_path, (char){ '\0' });
			int ret = stat(temp_path, &st);
			if (ret == 0 && S_ISREG(st.st_mode)) {
				goto success;
			}
			arr_clear(temp_path);
			view = sv_tail(view, n + 1);
			n = 0;
		} else {
			++n;
		}
	}

	arena_clear(&_vocar_temp_arena);
	return (Path) { 0 };
success: {
		Path path = {
			.exists = true,
			.is_absolute = true,
			.type = PATH_TO_FILE,
			.path = str_from_n(allocator, temp_path, arr_len(temp_path)),
		};
		arena_clear(&_vocar_temp_arena);
		return path;
	}
}
bool _path_mkdir(const char* file, int line, Path* path, const char* dir_name) {
	SView view = {
		.data = (void*)dir_name,
		.length = strlen(dir_name),
	};
	for (int i = 0; i < view.length; ++i) {
		if (view.data[i] == '/') { return false; }
	}

	IAllocator allocator = arena_allocator(&_vocar_temp_arena);

	char* temp_path = NULL;
	arr_reserve_a(&temp_path, &allocator, path->path.length + view.length + 1);

	arr_append_many_n(&temp_path, path->path.data, path->path.length);
	arr_append_many_n(&temp_path, view.data, view.length);
	arr_append(&temp_path, (char){ '\0' });

	if (mkdir(temp_path, 0755) == -1) {
		error_printf_fl(file, line, "%s\n", strerror(errno));
		return false;
	}
	info_printf_fl(file, line, "mkdir %s\n", temp_path);

	arena_clear(&_vocar_temp_arena);
	return true;
}
bool _path_mkdir_p(const char* file, int line, Path* path, const char* dir_name) {
	SView view = {
		.data = (void*)dir_name,
		.length = strlen(dir_name),
	};
	for (int i = 0; i < view.length; ++i) {
		if (view.data[i] == '/') { return false; }
	}

	IAllocator allocator = arena_allocator(&_vocar_temp_arena);

	char* temp_path = NULL;
	arr_reserve_a(&temp_path, &allocator, path->path.length + view.length + 1);

	arr_append_many_n(&temp_path, path->path.data, path->path.length);
	arr_append_many_n(&temp_path, view.data, view.length);
	arr_append(&temp_path, (char){ '\0' });

	if (mkdir(temp_path, 0755) == -1 && errno != EEXIST) {
		error_printf_fl(file, line, "%s\n", strerror(errno));
		return false;
	}
	info_printf_fl(file, line, "mkdir -p %s\n", temp_path);

	arena_clear(&_vocar_temp_arena);
	return true;
}
static bool _vocar_rm_rf(const char* file, int line, const char* path) {
	if (unlink(path) == 0) { return true; }
	if (errno != EISDIR && errno != EPERM) {
		error_printf_fl(file, line, "can't unlink file \"%s\" because\n%s\n", path, strerror(errno));
		return false;
	}

	DIR* dir = opendir(path);
	if (!dir) {
		error_printf_fl(file, line, "%s\n", strerror(errno));
		return false;
	}

	bool rc = true;
	struct dirent* e;
	while ((e = readdir(dir)) != NULL) {
		if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) { continue; }

		char child[4096];
		if (snprintf(child, sizeof(child), "%s/%s", path, e->d_name) >= (int)sizeof(child)) {
			error_printf_fl(file, line, "\"%s/%s\": path too long\n", path, e->d_name);
			rc = false;
			break;
		}

		if (!_vocar_rm_rf(file, line, child)) {
			rc = false;
			break;
		}
	}
	closedir(dir);

	if (rc && rmdir(path) == -1) {
		error_printf_fl(file, line, "%s\n", strerror(errno));	
		rc = false;
	}
	return rc;
}
bool _path_rm(const char* file, int line, Path* path, bool force) {
	if (!path->exists) { 
		error_printf_fl(file, line, "provided path doesn't exist\n");
		return false;
	}

	switch (path->type) {
		case PATH_TO_FILE:
			if (unlink(path->path.data) == -1) {
				error_printf_fl(file, line, "%s\n", strerror(errno));
				return false;
			}
			break;
		case PATH_TO_DIR:
			if (rmdir(path->path.data) == -1) {
				if (errno == ENOTEMPTY) {
					if (force) {
						return _vocar_rm_rf(file, line, path->path.data);
					} else {
						error_printf_fl(file, line, "directory not empty\n");
						return false;
					}
				}
				error_printf_fl(file, line, "%s\n", strerror(errno));
				return false;
			}
			break;
		default: assert(0 && "symlinks and similar unsupported");
	}
	
	path->exists = false;
	return true;
}
void path_deinit(Path* path) {
	str_deinit(&path->path);
	path->exists = false;
	path->is_absolute = false;
	path->type = PATH_TO_NOTHING;
}
void path_debug(Path* path) {
	if (path->exists) {
		printf("[  path  ]: %.*s\n"
				"[  type  ]: %s\n"
				"[absolute]: %s\n",
				STR_SPREAD(&path->path),
				path->type == PATH_TO_DIR ? "directory" : "file", 
				path->is_absolute ? "true" : "false");
	} else {
		printf("[  path  ]: <empty>\n");
	}
}

CMD _cmd_from(IAllocator* allocator, const char* command, ...) {
	assert(command != NULL);
	Path path;
	int len = strlen(command);
	assert(len > 0);

	if ((command[0] == '.' || command[0] == '/')) {
		path = path_from_n(allocator, command, len);
	} else {
		path = env_path_from_n(allocator, command, len);
	}

	CMD cmd = {
		.command = path,
		.arguments = NULL,
	};

	if (!cmd.command.exists) {
		return (CMD) { .valid = false, };
	}

	arr_set_allocator(&cmd.arguments, allocator);
	arr_append(&cmd.arguments, (char*){ path.path.data });

	va_list va;
	va_start(va, command);

	char* arg = va_arg(va, char*);
	while (arg != NULL) {
		arr_append(&cmd.arguments, arg);
		arg = va_arg(va, char*);
	}

	va_end(va);

	cmd.valid = true;
	return cmd;
}
CMD cmd_from_l(IAllocator* allocator, const char* command, const char* arguments[]) {
	assert(command != NULL);
	Path path;
	int len = strlen(command);
	assert(len > 0);
	
	if ((command[0] == '.' || command[0] == '/')) {
		path = path_from_n(allocator, command, len);
	} else {
		path = env_path_from_n(allocator, command, len);
	}

	CMD cmd = {
		.command = path,
		.arguments = NULL,
	};

	if (!cmd.command.exists) {
		return (CMD) { .valid = false, };
	}

	arr_set_allocator(&cmd.arguments, allocator);
	arr_append(&cmd.arguments, (char*){ path.path.data });

	for (int i = 0; arguments[i]; ++i) {
		arr_append(&cmd.arguments, arguments[i]);
	}

	cmd.valid = true;
	return cmd;
}
int _cmd_execute(CMD* cmd, const char* file, int line) {
	info_printf_fl(file, line, "executing:");
	for (int i = 0; i < arr_len(cmd->arguments); ++i) {
		info_printf_fl(file, line, " %s", cmd->arguments[i]);
	}
	info_printf_fl(file, line, "\n");

	pid_t pid = fork();
	if (pid == 0) {
		if (execv(cmd->command.path.data, cmd->arguments) == -1) {
			error_printf_fl(file, line, "%s\n", strerror(errno));
			abort();
		}
		exit(0);
	}
	int stat = 0;
	waitpid(pid, &stat, 0);
	if (!WIFEXITED(stat)) {
		return -1;
	}
	return WEXITSTATUS(stat);
}
void _cmd_rebuild_self(const char* file, int line, int argc, char** argv, const char* out_path, ...) {
	struct stat st = { 0 };
	if (stat(file, &st) != 0) {
		error_printf_fl(file, line, "failed to read file: %s\n", strerror(errno));
	}

	long curr = st.st_atime;
	if (stat(out_path, &st) != 0) {
		error_printf_fl(file, line, "failed to read out_file: %s\n", strerror(errno));
	}

	if (curr <= st.st_atime) { return; }

	IAllocator allocator = arena_allocator(&_vocar_temp_arena);

	const char** args = NULL;
	arr_set_allocator(&args, &allocator);
	arr_append_many_n(&args, ((const char*[]){ file, "-o", out_path }), 3);

	va_list va;
	va_start(va, out_path);

	const char* arg = va_arg(va, const char*);
	while (arg) {
		arr_append(&args, arg);
		arg = va_arg(va, const char*);
	}

	va_end(va);

	arr_append(&args, (char*){ NULL });
	CMD cmd = cmd_from_l(&allocator, "gcc", args);
	if (_cmd_execute(&cmd, file, line) != 0) {
		error_printf_fl(file, line, "%s\n", strerror(errno));
		return;
	}

	arr_clear(args);
	arr_append_many_n(&args, (const char**)argv, argc);
	arr_append(&args, (char*){ NULL });
	execv(out_path, (char**)args);
	exit(0);
}
void cmd_deinit(CMD* cmd) {
	path_deinit(&cmd->command);
	arr_deinit(&cmd->arguments);
	cmd->valid = false;
}

#endif // VOCAR_IMPLEMENTATION

#endif // _VOCAR_H_
