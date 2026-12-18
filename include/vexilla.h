#ifndef _VEXILLA_H_
#define _VEXILLA_H_

#include <stdbool.h>

// #define VEXILLA_IMPLEMENTATION

#ifdef VEXILLA_IMPLEMENTATION
#ifndef CYLIBX_IMPLEMENTATION
#define CYLIBX_IMPLEMENTATION
#endif // CYLIBX_IMPLEMENTATION

#ifndef NUNTI_IMPLEMENTATION
#define NUNTI_IMPLEMENTATION
#endif // NUNTI_IMPLEMENTATION
#endif // VEXILLA_IMPLEMENTATION

#define _flag_add(_func, FlagStruct, field, base_value, msg) _func(#field, offsetof(FlagStruct, field), false, base_value, msg)
#define _flag_add_required(_func, FlagStruct, field, base_value, msg) _func(#field, offsetof(FlagStruct, field), true, base_value, msg)
void _flag_add_bool(const char* name, int off, bool required, bool boolean, const char* msg);
#define flag_add_bool(FlagStruct, field, msg) _flag_add(_flag_add_bool, FlagStruct, field, false, msg)
void _flag_add_int(const char* name, int off, bool required, long int n, const char* msg);
#define flag_add_int(FlagStruct, field, base_value, msg) _flag_add(_flag_add_int, FlagStruct, field, base_value, msg)
#define flag_add_required_int(FlagStruct, field, msg) _flag_add_required(_flag_add_int, FlagStruct, field, 0, msg)
void _flag_add_double(const char* name, int off, bool required, double x, const char* msg);
#define flag_add_double(FlagStruct, field, base_value, msg) _flag_add(_flag_add_double, FlagStruct, field, base_value, msg)
#define flag_add_required_double(FlagStruct, field, msg) _flag_add_required(_flag_add_double, FlagStruct, field, 0.0, msg)
void _flag_add_str(const char* name, int off, bool required, const char* base_value, const char* msg);
#define flag_add_string(FlagStruct, field, base_value, msg) _flag_add(_flag_add_str, FlagStruct, field, base_value, msg)
#define flag_add_required_string(FlagStruct, field, msg) _flag_add_required(_flag_add_str, FlagStruct, field, "", msg)
void _flag_parse(const char* file, int line, void* flag, int argc, char** argv);
#define flag_parse(flag, argc, argv) _flag_parse(__FILE__, __LINE__, flag, argc, argv)
void flag_set_usage(const char* usage);
void flag_print_help(void);

#ifdef VEXILLA_IMPLEMENTATION

#include "./nunti.h"
#include "./cylibx.h"

struct _FlagValue {
	enum {
		_FLAG_BOOL,
		_FLAG_INT,
		_FLAG_DOUBLE,
		_FLAG_STR,
	} type;
	int off;
	union {
		bool b;
		long int n;
		double x;
		SView str;
	} as;
	SView msg;
	bool is_required;
	bool is_set;
};

struct _FlagDefKV {
	SView key;
	struct _FlagValue value;
};

static struct _FlagDefKV* _vexilla_flag_defs = NULL;
static String _vexilla_usage = { 0 };
static ArenaAllocator _vexilla_temp_arena = { 0 };
static IAllocator _vexilla_allocator = { 0 };

void _flag_add_bool(const char* name, int off, bool required, bool boolean, const char* msg) {
	if (!_vexilla_allocator.ptr) {
		_vexilla_allocator = arena_allocator(&_vexilla_temp_arena);
	}

	if (!_vexilla_flag_defs) {
		shm_set_allocator(&_vexilla_flag_defs, &_vexilla_allocator);
	}

	String str = str_from(&_vexilla_allocator, msg);
	struct _FlagValue val = {
		.off = off,
		.type = _FLAG_BOOL,
		.as.b = boolean,
		.msg = str_to_sv(&str),
		.is_required = required,
	};

	String key_str = str_from(&_vexilla_allocator, name);
	SView key = str_to_sv(&key_str);
	shm_put(&_vexilla_flag_defs, key, val);
}
void _flag_add_int(const char* name, int off, bool required, long int n, const char* msg) {
	if (!_vexilla_allocator.ptr) {
		_vexilla_allocator = arena_allocator(&_vexilla_temp_arena);
	}

	if (!_vexilla_flag_defs) {
		shm_set_allocator(&_vexilla_flag_defs, &_vexilla_allocator);
	}

	String str = str_from(&_vexilla_allocator, msg);
	struct _FlagValue val = {
		.off = off,
		.type = _FLAG_INT,
		.as.n = n,
		.msg = str_to_sv(&str),
		.is_required = required,
	};

	String key_str = str_from(&_vexilla_allocator, name);
	SView key = str_to_sv(&key_str);
	shm_put(&_vexilla_flag_defs, key, val);
}
void _flag_add_double(const char* name, int off, bool required, double x, const char* msg) {
	if (!_vexilla_allocator.ptr) {
		_vexilla_allocator = arena_allocator(&_vexilla_temp_arena);
	}

	if (!_vexilla_flag_defs) {
		shm_set_allocator(&_vexilla_flag_defs, &_vexilla_allocator);
	}

	String str = str_from(&_vexilla_allocator, msg);
	struct _FlagValue val = {
		.off = off,
		.type = _FLAG_DOUBLE,
		.as.x = x,
		.msg = str_to_sv(&str),
		.is_required = required,
	};

	String key_str = str_from(&_vexilla_allocator, name);
	SView key = str_to_sv(&key_str);
	shm_put(&_vexilla_flag_defs, key, val);
}
void _flag_add_str(const char* name, int off, bool required, const char* base_value, const char* msg) {
	if (!_vexilla_allocator.ptr) {
		_vexilla_allocator = arena_allocator(&_vexilla_temp_arena);
	}

	if (!_vexilla_flag_defs) {
		shm_set_allocator(&_vexilla_flag_defs, &_vexilla_allocator);
	}

	String str = str_from(&_vexilla_allocator, msg);
	String base = str_from(&_vexilla_allocator, base_value);
	struct _FlagValue val = {
		.off = off,
		.type = _FLAG_STR,
		.as.str = str_to_sv(&base),
		.msg = str_to_sv(&str),
		.is_required = required,
	};

	String key_str = str_from(&_vexilla_allocator, name);
	SView key = str_to_sv(&key_str);
	shm_put(&_vexilla_flag_defs, key, val);
}
void _flag_parse(const char* file, int line, void* flag, int argc, char** argv) {
	struct _FlagValue* value = NULL;
	SView saved = { 0 };

	for (int i = 1; i < argc; ++i) {
		SView arg = {
			.data = argv[i],
			.length = strlen(argv[i]),
		};

		if (sv_eq(arg, sv_from("--help")) || sv_eq(arg, sv_from("-h"))) {
			flag_print_help();
			exit(1);
		}

		if (!value) {
			if (arg.length > 1 && arg.data[0] == '-' && arg.data[1] == '-') {
				arg = sv_tail(arg, 2);
			} else {
				error_printf_fl(file, line, "\"%.*s\" is not a valid flag!\n", STR_SPREAD(&arg));
				flag_print_help();
				exit(1);
			}

			value = shm_get(_vexilla_flag_defs, arg);
			if (!value) {
				error_printf_fl(file, line, "\"%.*s\" is not a recognized flag\n", STR_SPREAD(&arg));
				flag_print_help();
				exit(1);
			}

			if (value->type == _FLAG_BOOL) {
				value->as.b = true;
				value = NULL;
			} 

			saved = arg;
		} else {
			bool success = true;

			switch (value->type) {
				case _FLAG_DOUBLE:
					value->as.x = sv_to_lf(arg, &success);
					break;
				case _FLAG_INT:
					value->as.n = sv_to_ll(arg, &success);
					break;
				case _FLAG_STR: {
					String temp_str = str_copy(&_vexilla_allocator, &arg);
					value->as.str = str_to_sv(&temp_str);
				} break;
				default: assert(0 && "unreachable");
			}

			value->is_set = true;

			if (!success) {
				error_printf_fl(file, line, "Unable to parse value provided for \"--%.*s\" flag\n"
						"Value:\"%.*s\"\n", STR_SPREAD(&saved), STR_SPREAD(&arg));
				flag_print_help();
				exit(1);
			}

			value = NULL;
		}
	}

	if (value) {
		error_printf_fl(file, line, "\"--%.*s\" flag is missing a value\n", STR_SPREAD(&saved));
	}

	IIter iter = shm_iterator(_vexilla_flag_defs);
	struct _FlagDefKV out = { 0 };
	while (iter_next(&iter, &out)) {
		if (out.value.is_required && !out.value.is_set) {
			error_printf_fl(file, line, "Flag \"--%.*s\" is required but wasn't provied!\n", STR_SPREAD(&out.key));
			flag_print_help();
			exit(1);
		}
		memcpy((uint8_t*)flag + out.value.off, &out.value.as,
				out.value.type == _FLAG_STR ? sizeof(SView) : sizeof(double));
	}
}
void flag_set_usage(const char* usage) {
	if (!_vexilla_allocator.ptr) {
		_vexilla_allocator = arena_allocator(&_vexilla_temp_arena);
	}
	_vexilla_usage = str_from(&_vexilla_allocator, usage);
}
void flag_print_help(void) {
	printf("Usage: %.*s\n", STR_SPREAD(&_vexilla_usage));
	
	printf("\t--%*.*s %s\n", -16, 4, "help", "print this help message");
	IIter iter = shm_iterator(_vexilla_flag_defs);
	struct _FlagDefKV out = { 0 };
	bool has_required = false;
	while (iter_next(&iter, &out)) {
		printf("\t--%*.*s%s %.*s\n", -15, STR_SPREAD(&out.key),
				out.value.is_required ? "*" : " ", STR_SPREAD(&out.value.msg));
		if (out.value.is_required) { has_required = true; }
	}

	if (has_required) {
		printf("\n * - a required flag\n");
	}
}

#endif // VEXILLA_IMPLEMENTATION

#endif // _VEXILLA_H_
