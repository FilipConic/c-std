#ifndef _NUNTI_H_
#define _NUNTI_H_

#include <stdarg.h>

#define NUNTI_IMPLEMENTATION

typedef struct _Logger {
	int (*info)(const char*, int, const char*, va_list);
	int (*warn)(const char*, int, const char*, va_list);
	int (*error)(const char*, int, const char*, va_list);
} Logger;

int info_printf_fl(const char* file, int line, const char* fmt, ...);
#define info_printf(...) info_printf_fl(__FILE__, __LINE__, __VA_ARGS__); 
int warn_printf_fl(const char* file, int line, const char* fmt, ...);
#define warn_printf(...) warn_printf_fl(__FILE__, __LINE__, __VA_ARGS__); 
int error_printf_fl(const char* file, int line, const char* fmt, ...);
#define error_printf(...) error_printf_fl(__FILE__, __LINE__, __VA_ARGS__); 

void set_logger(Logger logger);

#define NUNTI_ANSI_ESC "\x1B[0m"
#define NUNTI_ANSI_RED "\x1B[1;31m"
#define NUNTI_ANSI_GREEN "\x1B[1;32m"
#define NUNTI_ANSI_YELLOW "\x1B[1;33m"
#define NUNTI_ANSI_BLUE "\x1B[1;34m"
#define NUNTI_ANSI_BRIGHT_BLUE "\x1B[1;94m"

#ifdef NUNTI_IMPLEMENTATION

#include <stdio.h>

#ifndef TRIBULIB_IMPLEMENTATION
#define TRIBULIB_IMPLEMENTATION
#endif // TRIBULIB_IMPLEMENTATION

#include "tribulib.h"

#ifndef NUNTI_MAX_LEN
#define NUNTI_MAX_LEN 100
#endif // NUNTI_MAX_LEN

static char _nunti_small_buf[NUNTI_MAX_LEN * 2] = { 0 };
static ArenaAllocator _nunti_buffer_arena = { 0 };

static char _nunti_info_buf[NUNTI_MAX_LEN] = { 0 };
static int _nunti_info_len = 0;
int _nunti_main_info(const char* file, int line, const char* fmt, va_list va) {
	va_list vc;
	va_copy(vc, va);
	int temp_count = vsnprintf(NULL, 0, fmt, vc);

	char* temp_buf = NULL;
	if (temp_count < NUNTI_MAX_LEN * 2) {
		temp_buf = _nunti_small_buf;
	} else {
		FatPtr block = arena_allocate(&_nunti_buffer_arena, temp_count);
		assert(!block_is_null(block));
		temp_buf = block.ptr;
	}
	vsnprintf(temp_buf, temp_count + 1, fmt, va);

	int n = 0;
	for (int i = 0; i < temp_count; ++i) {
		char c = temp_buf[i];
		if (c == '\n') {
			n += printf(NUNTI_ANSI_GREEN"[ INFO ]: "NUNTI_ANSI_BLUE"%s:%d: "NUNTI_ANSI_ESC, file, line);
			n += printf("%.*s\n", _nunti_info_len, _nunti_info_buf);
			_nunti_info_len = 0;
		} else {
			_nunti_info_buf[_nunti_info_len++] = c;
		}

		if (_nunti_info_len == NUNTI_MAX_LEN) {
			n += printf(NUNTI_ANSI_GREEN"[ INFO ]: "NUNTI_ANSI_BLUE"%s:%d: "NUNTI_ANSI_ESC, file, line);
			n += printf("%.*s\n", _nunti_info_len, _nunti_info_buf);
			_nunti_info_len = 0;
			if (i + 1 < temp_count) {
				_nunti_info_buf[_nunti_info_len++] = ' ';
				_nunti_info_buf[_nunti_info_len++] = '\\';
				_nunti_info_buf[_nunti_info_len++] = ' ';
			}
		} 
	}
	arena_clear(&_nunti_buffer_arena);
	return n;
}

static char _nunti_warn_buf[NUNTI_MAX_LEN] = { 0 };
static int _nunti_warn_len = 0;
int _nunti_main_warn(const char* file, int line, const char* fmt, va_list va) {
	va_list vc;
	va_copy(vc, va);
	int temp_count = vsnprintf(NULL, 0, fmt, vc);

	char* temp_buf = NULL;
	if (temp_count < NUNTI_MAX_LEN * 2) {
		temp_buf = _nunti_small_buf;
	} else {
		FatPtr block = arena_allocate(&_nunti_buffer_arena, temp_count);
		assert(!block_is_null(block));
		temp_buf = block.ptr;
	}
	vsnprintf(temp_buf, temp_count + 1, fmt, va);

	int n = 0;
	for (int i = 0; i < temp_count; ++i) {
		char c = temp_buf[i];
		if (c == '\n') {
			n += printf(NUNTI_ANSI_YELLOW"[ WARN ]: "NUNTI_ANSI_BLUE"%s:%d: "NUNTI_ANSI_ESC, file, line);
			n += printf("%.*s\n", _nunti_warn_len, _nunti_warn_buf);
			_nunti_warn_len = 0;
		} else {
			_nunti_warn_buf[_nunti_warn_len++] = c;
		}

		if (_nunti_warn_len == NUNTI_MAX_LEN) {
			n += printf(NUNTI_ANSI_YELLOW"[ WARN ]: "NUNTI_ANSI_BLUE"%s:%d: "NUNTI_ANSI_ESC, file, line);
			n += printf("%.*s\n", _nunti_warn_len, _nunti_warn_buf);
			_nunti_warn_len = 0;
			if (i + 1 < temp_count) {
				_nunti_warn_buf[_nunti_warn_len++] = ' ';
				_nunti_warn_buf[_nunti_warn_len++] = '\\';
				_nunti_warn_buf[_nunti_warn_len++] = ' ';
			}
		} 
	}
	arena_clear(&_nunti_buffer_arena);
	return n;
}

static char _nunti_error_buf[NUNTI_MAX_LEN] = { 0 };
static int _nunti_error_len = 0;
int _nunti_main_error(const char* file, int line, const char* fmt, va_list va) {
	va_list vc;
	va_copy(vc, va);
	int temp_count = vsnprintf(NULL, 0, fmt, vc);

	char* temp_buf = NULL;
	if (temp_count < NUNTI_MAX_LEN * 2) {
		temp_buf = _nunti_small_buf;
	} else {
		FatPtr block = arena_allocate(&_nunti_buffer_arena, temp_count);
		assert(!block_is_null(block));
		temp_buf = block.ptr;
	}
	vsnprintf(temp_buf, temp_count + 1, fmt, va);

	int n = 0;
	for (int i = 0; i < temp_count; ++i) {
		char c = temp_buf[i];
		if (c == '\n') {
			n += fprintf(stderr, NUNTI_ANSI_RED"[ ERROR ]: "NUNTI_ANSI_BLUE"%s:%d: "NUNTI_ANSI_ESC, file, line);
			n += fprintf(stderr, "%.*s\n", _nunti_error_len, _nunti_error_buf);
			_nunti_error_len = 0;
		} else {
			_nunti_error_buf[_nunti_error_len++] = c;
		}

		if (_nunti_error_len == NUNTI_MAX_LEN) {
			n += fprintf(stderr, NUNTI_ANSI_RED"[ ERROR ]: "NUNTI_ANSI_BLUE"%s:%d: "NUNTI_ANSI_ESC, file, line);
			n += fprintf(stderr, "%.*s\n", _nunti_error_len, _nunti_error_buf);
			_nunti_error_len = 0;
			if (i + 1 < temp_count) {
				_nunti_error_buf[_nunti_error_len++] = ' ';
				_nunti_error_buf[_nunti_error_len++] = '\\';
				_nunti_error_buf[_nunti_error_len++] = ' ';
			}
		} 
	}
	arena_clear(&_nunti_buffer_arena);
	return n;
}

static Logger _main_logger = { 
	.info = _nunti_main_info,
	.warn = _nunti_main_warn,
	.error = _nunti_main_error,
};

int info_printf_fl(const char* file, int line, const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	if (!_main_logger.info) { return 0; }
	int n = _main_logger.info(file, line, fmt, va);
	va_end(va);
	return n;
}
int warn_printf_fl(const char* file, int line, const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	if (!_main_logger.warn) { return 0; }
	int n = _main_logger.warn(file, line, fmt, va);
	va_end(va);
	return n;
}
int error_printf_fl(const char* file, int line, const char* fmt, ...) {
	va_list va;
	va_start(va, fmt);
	if (!_main_logger.error) { return 0; }
	int n = _main_logger.error(file, line, fmt, va);
	va_end(va);
	return n;
}

void set_logger(Logger logger) {
	_main_logger = logger;
}

#endif // NUNTI_IMPLEMENTATION

#endif // _NUNTI_H_
