#ifndef _CYLIBX_H_
#define _CYLIBX_H_

#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>

// #define CYLIBX_IMPLEMENTATION 

#ifdef CYLIBX_IMPLEMENTATION
#ifndef TRIBULIB_IMPLEMENTATION
#define TRIBULIB_IMPLEMENTATION
#endif // TRIBULIB_IMPLEMENTATION
#endif // CYLIBX_IMPLEMENTATION

#include "tribulib.h"

/*
 * path
 */

/*
 * generic iterator interface
 */

typedef struct _IteratorInterface {
	void* ptr;
	int32_t counter;
	uint32_t size;
	struct {
		bool (*next)(void*, int32_t*, uint32_t, void*);
	} vtab;
} IIter;

bool iter_next(IIter* iter, void* out);

/*
 * helper macros and functions
 */

const void* _get_ptr(const void* ptr);
#define _get_len(T, ptr) (_get_ptr(ptr) ? (int)((T*)_get_ptr(ptr) - 1)->length : 0)

/*
 * array list
 */

#ifndef ARRAY_BASE_SIZE
#define ARRAY_BASE_SIZE 32
#endif // ARENA_BASE_SIZE

struct _ArrayHeader {
	int length;
	int capacity;
	IAllocator* allocator;
};

#define _array_header(arr) ((arr) != NULL ? (struct _ArrayHeader*)(arr) - 1 : NULL)
#define arr_len(arr) _get_len(struct _ArrayHeader, arr)
#define arr_set_allocator(arr_ptr, alloc_ptr) do { \
	int _vs = sizeof(**(arr_ptr)); \
	if (*(arr_ptr) == NULL) { \
		*(arr_ptr) = _array_init_with_alloc(alloc_ptr, _vs, ARENA_BASE_SIZE); \
	} else { \
		struct _ArrayHeader* _h = _array_header(*(arr_ptr)); \
		FatPtr _b = a_allocate(alloc_ptr, sizeof(struct _ArrayHeader) + _h->capacity * _vs); \
		if (block_is_null(_b)) { break; } \
		struct _ArrayHeader* _hh = _b.ptr; \
		memcpy(_hh, _h, sizeof(struct _ArrayHeader) + _h->capacity * _vs); \
		arr_deinit(arr_ptr); \
		_hh->allocator = (alloc_ptr); \
		*(arr_ptr) = (void*)(_hh + 1); \
	} \
} while(0)
#define arr_reserve_a(arr_ptr, alloc_ptr, n) do { \
	int _vs = sizeof(**(arr_ptr)); \
	if (*(arr_ptr) == NULL) { \
		*(arr_ptr) = _array_init_with_alloc(alloc_ptr, _vs, n); \
	} else { \
		struct _ArrayHeader* _h = _array_header(*(arr_ptr)); \
		if (_h->capacity >= (n)) { break; } \
		FatPtr block = { \
			.ptr = _h, \
			.size = sizeof(*_h) + _h->capacity * _vs, \
		}; \
		_h->allocator = alloc_ptr; \
		a_reallocate(alloc_ptr, &block, (n) * _vs); \
	} \
} while(0)
#define arr_reserve(arr_ptr, n) do { \
	if (*(arr_ptr) == NULL) { break; } \
	struct _ArrayHeader* _h = _array_header(*(arr_ptr)); \
	if (_h->capacity >= (n)) { break; } \
	int _vs = sizeof(**(arr_ptr)); \
	FatPtr block = { \
		.ptr = _h, \
		.size = sizeof(*_h) + _h->capacity * _vs, \
	}; \
	a_reallocate(_h->allocator, &block, (n) * _vs); \
} while(0)
#define arr_append(arr_ptr, value) do { \
	static_assert(sizeof(**(arr_ptr)) == sizeof(value), "value being appended must be the same size as the container type"); \
	int _vs = sizeof(**(arr_ptr)); \
	if (*(arr_ptr) == NULL) { \
		*(arr_ptr) = _array_init_with_alloc(NULL, _vs, ARRAY_BASE_SIZE); \
	} \
	struct _ArrayHeader* _h = _array_header(*(arr_ptr)); \
	if (_h->length >= _h->capacity) { \
		FatPtr _b = { \
			.ptr = _h, \
			.size = sizeof(*_h) + _vs * _h->capacity, \
		}; \
		_h->capacity <<= 1; \
		if (!a_reallocate(_h->allocator, &_b, sizeof(*_h) + _vs * _h->capacity)) { break; } \
		_h = _b.ptr; \
		*(arr_ptr) = (void*)(_h + 1); \
	} \
	memcpy(*(arr_ptr) + _h->length, &(value), _vs); \
	++_h->length; \
} while(0)
#define arr_append_many_n(arr_ptr, src, n) do { \
	static_assert(sizeof(**(arr_ptr)) == sizeof(*(src)), "value being appended must be the same size as the container type"); \
	int _vs = sizeof(**(arr_ptr)); \
	if (*(arr_ptr) == NULL) { \
		*(arr_ptr) = _array_init_with_alloc(NULL, sizeof(**(arr_ptr)), (n) > ARENA_BASE_SIZE ? (n) : ARENA_BASE_SIZE); \
	} \
	if (*(arr_ptr) == (src)) { TODO_MSG("implement self appending"); }\
	struct _ArrayHeader* _h = _array_header(*(arr_ptr)); \
	if (_h->length + (n) > _h->capacity) { \
		FatPtr _b = { \
			.ptr = *(arr_ptr), \
			.size = sizeof(*_h) + _vs * _h->capacity, \
		}; \
		while (_h->length + (n) > (_h->capacity <<= 1)); \
		if (!a_reallocate(_h->allocator, &_b, sizeof(*_h) + _vs * _h->capacity)) { break; } \
		*(arr_ptr) = _b.ptr; \
		_h = _array_header(*(arr_ptr)); \
	} \
	memcpy(*(arr_ptr) + _h->length, (src), _vs * (n)); \
	_h->length += (n); \
} while(0)
#define arr_append_many(arr_ptr, src) arr_append_many_n(arr_ptr, src, sizeof(src) / sizeof(*(src)))
#define arr_append_array(arr_ptr, arr) arr_append_many_n(arr_ptr, arr, arr_len(arr))
#define arr_insert(arr_ptr, idx, value) do { \
	static_assert(sizeof(**(arr_ptr)) == sizeof(value), "value being appended must be the same size as the container type"); \
	int _vs = sizeof(**(arr_ptr)); \
	if (*(arr_ptr) == NULL) { \
		*(arr_ptr) = _array_init_with_alloc(NULL, sizeof(**(arr_ptr)), ARENA_BASE_SIZE); \
	} \
	struct _ArrayHeader* _h = _array_header(*(arr_ptr)); \
	if (_h->length >= _h->capacity) { \
		FatPtr _b = { \
			.ptr = *(arr_ptr), \
			.size = sizeof(*_h) + _vs * _h->capacity, \
		}; \
		_h->capacity <<= 1; \
		if (!a_reallocate(_h->allocator, &_b, sizeof(*_h) + _vs * _h->capacity)) { break; } \
		*(arr_ptr) = _b.ptr; \
		_h = _array_header(*(arr_ptr)); \
	} \
	memmove(*(arr_ptr) + (idx) + 1, *(arr_ptr) + (idx), _vs * (_h->length - (idx))); \
	memcpy(*(arr_ptr) + (idx), &(value), _vs); \
	++_h->length; \
} while(0)
#define arr_remove(arr, idx) do { \
	int _vs = sizeof(*(arr)); \
	if ((arr) == NULL) { break; } \
	struct _ArrayHeader* _h = _array_header(arr); \
	assert(0 <= (idx) && (idx) <= _h->length - 1 && "arr_remove index out of range"); \
	--_h->length; \
	if ((idx) != _h->length - 1) { \
		memmove((arr) + (idx), (arr) + (idx) + 1, _vs * (_h->length - (idx))); \
	} \
} while(0)
#define arr_remove_range(arr, start, end) do { \
	int _vs = sizeof(*(arr)); \
	(void)_vs; \
	if ((arr) == NULL) { break; } \
	struct _ArrayHeader* _h = _array_header(arr); \
	assert((start) < (end) && 0 <= (start) && (end) <= _h->length && "arr_remove_range start or end out of range"); \
	if ((end) == _h->length) { \
		_h->length -= (end) - (start); \
	} else { \
		TODO_MSG("array range remove only made for poping multiple elements off the end"); \
	} \
} while(0)
#define arr_pop(arr) do { \
	if ((arr) == NULL) { break; } \
	struct _ArrayHeader* _h = _array_header(arr); \
	--_h->length; \
} while(0)
#define arr_unordered_remove(arr, idx) do { \
	int _vs = sizeof(*(arr)); \
	if ((arr) == NULL) { break; } \
	struct _ArrayHeader* _h = _array_header(arr); \
	__typeof__(*(arr)) _t = { 0 }; \
	--_h->length; \
	memcpy(&_t, (arr) + _h->length, _vs); \
	memcpy((arr) + _h->length, (arr) + (idx), _vs); \
	memcpy((arr) + (idx), &_t, _vs); \
} while(0)
#define arr_copy(arr) ((__typeof__(*(arr))*)_array_copy(arr, _array_header(arr)->allocator, sizeof(*(arr))))
#define arr_copy_a(arr, alloc) ((__typeof__(*(arr))*)_array_copy(arr, &(alloc), sizeof(*(arr))))
#define arr_clear(arr) do { \
	if ((arr) == NULL) { break; } \
	struct _ArrayHeader* _h = _array_header(arr); \
	_h->length = 0; \
} while(0)
#define arr_deinit(arr_ptr) do { \
	if (*(arr_ptr) == NULL) { break; } \
	int _vs = sizeof(**(arr_ptr)); \
	struct _ArrayHeader* _h = _array_header(*(arr_ptr)); \
	a_deallocate(_h->allocator, (FatPtr){ .ptr = _h, .size = sizeof(struct _ArrayHeader) + _h->capacity * _vs }); \
	*(arr_ptr) = NULL; \
} while(0)
#define arr_iterator(arr) _array_iterator(arr, sizeof(*(arr)))

void* _array_init_with_alloc(IAllocator* alloc, size_t size, size_t base_size);
IAllocator* arr_get_allocator(void* arr);
void* _array_copy(void* arr, IAllocator* alloc, size_t size);
IIter _array_iterator(void* arr, int size);

/*
 * string builder,
 * strings,
 * string views
 */

/*
 * string builder,
 * owns its own memory,
 * shouldn't be read,
 * should be used as write only and generate useful strings
 */

struct _StringBuilderChunk {
	char* data;
	uint32_t length;
	uint32_t capacity;

	struct _StringBuilderChunk* next;
};

typedef struct _StringBuilder {
	IAllocator* allocator;
	struct _StringBuilderChunk root;
	size_t length;
} StrBuilder;

void sb_set_allocator(StrBuilder* sb, IAllocator* allocator);
int sb_append_n(StrBuilder* sb, char* cstr, size_t n);
#define sb_append(sb, cstr) sb_append_n(sb, cstr, strlen(cstr))
#define sb_append_str(sb, str) sb_append_n(sb, (str)->data, (str)->length)
int sb_append_fmt(StrBuilder* sb, const char* fmt, ...);
void sb_clear(StrBuilder* sb);
ssize_t sb_append_file(StrBuilder* sb, int fd);
ssize_t sb_to_file(StrBuilder* sb, int fd);
void sb_free(StrBuilder* sb);

/*
 * basic string,
 * owns its underlying value,
 * should be used as read only,
 * is NULL terminated
 */

typedef struct _String {
	char* data;
	int32_t length;
	IAllocator* allocator;
} String;

#define STR_SPREAD(str) (int)(str)->length, (str)->data 

String sb_to_str(StrBuilder* sb, IAllocator* allocator);
String sb_range(StrBuilder* sb, IAllocator* allocator, size_t start, size_t end);
String str_from_n(IAllocator* allocator, const char* cstr, size_t n);
#define str_from(alloc_ptr, cstr) str_from_n(alloc_ptr, cstr, strlen(cstr))
#define str_copy(alloc_ptr, str) str_from_n(alloc_ptr, (str)->data, (str)->length)
void str_deinit(String* str);

/*
 * string view,
 * doesn't own its own memory,
 * points at another string,
 * doesn't have to be NULL terminated
 */

typedef struct _StringView {
	char* data;
	int length;
} SView;

SView sv_from_n(const char* cstr, size_t n);
#define sv_from(cstr) sv_from_n(cstr, strlen(cstr))
#define str_to_sv(str) sv_from_n((str)->data, (str)->length)
IIter sv_iter_tor(SView* sv, char split_val);
int64_t sv_to_ll(SView sv, bool* success);
double sv_to_lf(SView sv, bool* success);
SView sv_empty(void);
bool sv_is_empty(SView sv);
SView sv_head(SView sv, int n);
SView sv_tail(SView sv, int n);
SView sv_trim_l(SView sv);
SView sv_trim_r(SView sv);
SView sv_trim(SView sv);
int sv_count(SView sv, char c);
bool sv_split_by(SView in, SView seq, SView* before, SView* after);
bool sv_expect(SView sv, SView to_expect);
bool sv_eq(SView sv1, SView sv2);
bool sv_contains(SView sv, SView to_contain);

/*
 * hashmap,
 * uses an array that holds the data such that it can be easily iterated,
 * and uses a bitmap to remember the free, the filled and dead slots
 */

struct _HashmapHeader {
	IAllocator* allocator;

	uint32_t capacity;
	uint32_t length;
};

struct _HashmapChunk {
	uint32_t pos : 30;
	uint8_t taken : 1;
	uint8_t dead : 1;
};
#ifndef CYX_HM_BASE_SIZE
#define CYX_HM_BASE_SIZE 64
#endif // CYX_HM_BASE_SIZE

void _hashmap_init(void** hm_ptr, IAllocator* allocator, size_t size, size_t capacity);
void _hashmap_put(void** hm_ptr, void* key, void* value, size_t size, size_t key_size, size_t value_size, size_t offset);
void* _hashmap_get_value(void* hm, void* key, size_t size, size_t key_size, size_t offset);
void _hashmap_remove(void* hm, void* key, size_t size, size_t key_size);
void* _hashmap_copy(void* hm, IAllocator* allocator, size_t size, size_t key_size, size_t value_size, size_t offset);
IIter _hashmap_iterator(void* hm, int size);
void _hashmap_deinit(void** hm_ptr, size_t size);

#define hm_len(hm) _get_len(struct _HashmapHeader, hm)
#define _hashmap_static_assert(hm_ptr) do { \
	static_assert(sizeof(__typeof__((*(hm_ptr))->key)) >= 1 && sizeof(__typeof__((*(hm_ptr))->value)) >= 1, \
			"hm must be a pointer to a struct of keys and values, struct { T1 key; T2 value; }* hm"); \
} while (0)
#define _hashmap_static_assert_k(hm_ptr, k) do { \
	_hashmap_static_assert(hm_ptr); \
	static_assert(sizeof(__typeof__((*(hm_ptr))->key)) == sizeof(__typeof__(k)), \
			"key inside the struct and the one passed must be the same size"); \
} while (0)
#define _hashmap_static_assert_kv(hm_ptr, k, v) do { \
	_hashmap_static_assert_k(hm_ptr, k); \
	static_assert(sizeof(__typeof__((*(hm_ptr))->value)) == sizeof(__typeof__(v)), \
			"value inside the struct and the one passed must be the same size"); \
} while (0)

#define hm_set_allocator(hm_ptr, allocator) do { \
	_hashmap_static_assert(hm_ptr); \
	_hashmap_init((void**)hm_ptr, (allocator), sizeof(**(hm_ptr)), 0); \
} while (0)
#define hm_put(hm_ptr, k, v) do { \
	_hashmap_static_assert_kv(hm_ptr, k, v); \
	_hashmap_put((void**)(hm_ptr), &(k), &(v), sizeof(**(hm_ptr)), sizeof(__typeof__((*(hm_ptr))->key)), \
			sizeof(__typeof__((*(hm_ptr))->value)), offsetof(__typeof__(**(hm_ptr)), value)); \
} while (0)
#define hm_get(hm, k) \
	(__typeof__((hm)->value)*)_hashmap_get_value(hm, &(k), sizeof(*(hm)), sizeof(__typeof__((hm)->key)), offsetof(__typeof__(*(hm)), value))
#define hm_remove(hm, k) do { \
	_hashmap_static_assert_k(&(hm), k); \
	_hashmap_remove(hm, &(k), sizeof(*(hm)), sizeof(__typeof__((hm)->key))); \
} while (0)
#define hm_copy(hm, allocator) \
	(__typeof__(*(hm))*)_hashmap_copy(hm, allocator, sizeof(*(hm)), \
			sizeof(__typeof__((hm)->key)), sizeof(__typeof__((hm)->value)), offsetof(__typeof__(*(hm)), value))
#define hm_iterator(hm) _hashmap_iterator(hm, sizeof(*(hm)))
#define hm_deinit(hm_ptr) do { \
	_hashmap_static_assert(hm_ptr); \
	_hashmap_deinit(hm_ptr, sizeof(**(hm_ptr))); \
} while (0)

/*
 * hashset,
 * uses an array that holds the data such that it can be easily iterated,
 * and uses a bitmap to remember the free, the filled and dead slots
 */

struct _HashsetHeader {
	IAllocator* allocator;

	int capacity;
	int length;
};

struct _HashsetChunk {
	uint32_t pos : 30;
	uint8_t taken : 1;
	uint8_t dead : 1;
};

#ifndef CYX_HS_BASE_SIZE
#define CYX_HS_BASE_SIZE 64
#endif // CYX_HS_BASE_SIZE

#define hs_len(hs) _get_len(struct _HashsetHeader, hs)

void _hashset_init(void** hs_ptr, IAllocator* allocator, size_t size, size_t capacity);
void _hashset_add_value(void** hs, void* value, size_t size);
bool _hashset_contains_value(void* hs, void* value, size_t size);
void _hashset_remove_value(void* hs, void* value, size_t size);
void _hashset_deinit(void** hs_ptr, size_t size);

#define _hashset_static_assert(hs_ptr, value) do { \
	static_assert(sizeof(**(hs_ptr)) == sizeof(value), \
			"value being passed to hashset must be the same type as the hashset"); \
} while (0)

#define hs_set_allocator(hs_ptr, allocator) _hashset_init((void**)(hs_ptr), allocator, sizeof(**(hs_ptr)))
#define hs_add(hs_ptr, value) do { \
	_hashset_static_assert(hs_ptr, value); \
	_hashset_add_value((void**)hs_ptr, &(value), sizeof(**(hs_ptr))); \
} while (0)
#define hs_contains(hs, value) _hashset_contains_value(hs, &(value), sizeof(*(hs)))
#define hs_remove(hs, value) do { \
	_hashset_static_assert(&(hs), value); \
	_hashset_remove_value(hs, &(value), sizeof(*(hs))); \
} while (0)
#define hs_iterator(hs) _hashset_iterator(hs, sizeof(*(hs)))
#define hs_deinit(hs_ptr) _hashset_deinit((void**)hs_ptr, sizeof(**(hs_ptr)))

/*
 * hashmap,
 * uses an array that holds the data such that it can be easily iterated,
 * and uses a bitmap to remember the free, the filled and dead slots
 */

IAllocator* shm_get_allocator(void* shm);
void _string_hashmap_init(void** shm_ptr, IAllocator* allocator, size_t size, size_t capacity);
void _string_hashmap_put(void** shm_ptr, SView key, void* value, size_t size, size_t value_size, size_t offset);
void* _string_hashmap_get_value(void* shm, SView key, size_t size, size_t offset);
void _string_hashmap_remove(void* shm, SView key, size_t size);
void* _string_hashmap_copy(void* shm, IAllocator* allocator, size_t size, size_t value_size, size_t offset);
IIter _string_hashmap_iterator(void* shm, size_t size);
void _string_hashmap_deinit(void** hm_ptr, size_t size);

#define shm_len(hm) _get_len(struct _HashmapHeader, hm)
#define _string_hashmap_static_assert(shm_ptr) do { \
	static_assert(sizeof((*(shm_ptr))->key) == sizeof(SView) && sizeof(__typeof__((*(shm_ptr))->value)) >= 1, \
			"shm must be a pointer to a struct of keys and values, struct { SView key; T value; }* shm"); \
} while (0)
#define _string_hashmap_static_assert_k(shm_ptr, k) do { \
	_string_hashmap_static_assert(shm_ptr); \
	static_assert(sizeof((*(shm_ptr))->key) == sizeof(__typeof__(k)), \
			"key inside the struct and the one passed must be the same size"); \
} while (0)
#define _string_hashmap_static_assert_kv(shm_ptr, k, v) do { \
	_string_hashmap_static_assert_k(shm_ptr, k); \
	static_assert(sizeof(__typeof__((*(shm_ptr))->value)) == sizeof(__typeof__(v)), \
			"value inside the struct and the one passed must be the same size"); \
} while (0)

#define shm_set_allocator(shm_ptr, allocator) do { \
	_string_hashmap_static_assert(shm_ptr); \
	_string_hashmap_init((void**)(shm_ptr), (allocator), sizeof(**(shm_ptr)), 0); \
} while (0)
#define shm_put(shm_ptr, k, v) do { \
	_string_hashmap_static_assert_kv(shm_ptr, k, v); \
	_string_hashmap_put((void**)(shm_ptr), k, &(v), sizeof(**(shm_ptr)), \
			sizeof(__typeof__((*(shm_ptr))->value)), offsetof(__typeof__(**(shm_ptr)), value)); \
} while (0)
#define shm_get(shm, k) \
	(__typeof__((shm)->value)*)_string_hashmap_get_value(shm, k, sizeof(*(shm)), offsetof(__typeof__(*(shm)), value))
#define shm_remove(shm, k) do { \
	_string_hashmap_static_assert_k(&(shm), k); \
	_string_hashmap_remove(shm, k, sizeof(*(shm))); \
} while (0)
#define shm_copy(shm, allocator) \
	(__typeof__(*(shm))*)_string_hashmap_copy(shm, allocator, sizeof(*(shm)), \
			sizeof((shm)->value), offsetof(__typeof__(*(shm)), value))
#define shm_iterator(shm) _string_hashmap_iterator(shm, sizeof(*(shm)))
#define shm_deinit(shm_ptr) do { \
	_string_hashmap_static_assert(shm_ptr); \
	_string_hashmap_deinit((void**)shm_ptr, sizeof(**(shm_ptr))); \
} while (0)

#ifdef CYLIBX_IMPLEMENTATION

#include <stdarg.h>
#include <ctype.h>
#include <fcntl.h>

bool iter_next(IIter* iter, void* out) {
	assert(out != NULL && "out variable has to be pointing somewhere");
	assert(iter->vtab.next != NULL && "iterator passed to iter_next doesn't contain next method");

	if (iter->counter < 0) { return false; }
	if (iter->vtab.next(iter->ptr, &iter->counter, iter->size, out)) {
		return true;
	}
	iter->counter = -1;
	return false;
}

const void* _get_ptr(const void* ptr) {
	return ptr;
}

void* _array_init_with_alloc(IAllocator* alloc, size_t size, size_t base_size) {
	FatPtr b = a_allocate(alloc, sizeof(struct _ArrayHeader) + base_size * size);
	if (block_is_null(b)) { return NULL; }

	struct _ArrayHeader* h = b.ptr;
	h->capacity = ARRAY_BASE_SIZE;
	h->length = 0;
	h->allocator = alloc;

	return h + 1;
}
IAllocator* arr_get_allocator(void* arr) {
	if (!arr) { return NULL; }
	struct _ArrayHeader* header = _array_header(arr);
	return header->allocator;
}
void* _array_copy(void* arr, IAllocator* alloc, size_t size) {
	struct _ArrayHeader* h = _array_header(arr);

	FatPtr block = a_allocate(alloc, sizeof(*h) + size * h->capacity);
	if (block_is_null(block)) {
		return NULL;
	}

	memcpy(block.ptr, arr, sizeof(*h) + size * h->capacity);
	struct _ArrayHeader* arr_cp = block.ptr;
	arr_cp->allocator = alloc;

	return arr_cp;
}
bool _array_next(void* arr, int32_t* counter, uint32_t size, void* out) {
	struct _ArrayHeader* h = _array_header(arr);
	if (*counter >= (int32_t)h->length) {
		return false;
	}
	memcpy(out, (uint8_t*)arr + size * (*counter), size);
	++(*counter);
	return true;
}
IIter _array_iterator(void* arr, int size) {
	assert(arr != NULL && "can't create an iterator out of a NULL array");
	return (IIter) {
		.ptr = arr,
		.counter = 0,
		.size = size,
		.vtab = {
			.next = _array_next,
		},
	};
}

void sb_set_allocator(StrBuilder* sb, IAllocator* allocator) {
	sb->allocator = allocator;
}
struct _StringBuilderChunk* _sb_new_chunk(IAllocator* allocator, struct _StringBuilderChunk* prev) {
	size_t cap = prev->capacity << 1;
	if (!cap) { cap = 4096; }
	FatPtr block = a_allocate(allocator, sizeof(struct _StringBuilderChunk) + cap);
	assert(!block_is_null(block));

	struct _StringBuilderChunk* chunk = block.ptr;
	chunk->data = (char*)(chunk + 1);
	chunk->capacity = cap;
	chunk->length = 0;
	return chunk;
}
int sb_append_n(StrBuilder* sb, char* cstr, size_t n) {
	struct _StringBuilderChunk* chunk = &sb->root;
	while (chunk && chunk->capacity == chunk->length) {
		if (chunk->next) {
			chunk = chunk->next;
			break;
		}
		chunk->next = _sb_new_chunk(sb->allocator, chunk);
		chunk = chunk->next;
	}
	assert(chunk->capacity >= chunk->length);
	if (chunk->capacity >= chunk->length + n) {
		memcpy(chunk->data + chunk->length, cstr, n);
		chunk->length += n;
		sb->length += n;
		return n;
	} 
	size_t first_n = chunk->capacity - chunk->length;
	memcpy(chunk->data + chunk->length, cstr, first_n);
	size_t second_n = n - first_n;
	if (!chunk->next) {
		chunk->next = _sb_new_chunk(sb->allocator, chunk);
	}
	chunk = chunk->next;
	memcpy(chunk->data + chunk->length, cstr + first_n, second_n);
	sb->length += n;
	chunk->length += n;
	return n;
}
int sb_append_fmt(StrBuilder* sb, const char* fmt, ...) {
	ArenaAllocator arena = { 0 };

	va_list va;
	va_start(va, fmt); 
	int n = vsnprintf(NULL, 0, fmt, va);
	FatPtr buf = arena_allocate(&arena, n + 1);
	assert(!block_is_null(buf));
	va_end(va);

	va_start(va, fmt);
	vsnprintf(buf.ptr, n + 1, fmt, va);
	sb_append_n(sb, buf.ptr, n);
	va_end(va);

	arena_deinit(&arena);
	return n;
}
void sb_clear(StrBuilder* sb) {
	struct _StringBuilderChunk* chunk = &sb->root;
	sb->length = 0;
	chunk->length = 0;
	while (chunk->next) {
		chunk = chunk->next;
		chunk->length = 0;
	}
}
ssize_t sb_append_file(StrBuilder* sb, int fd) {
	char buf[1024] = { 0 };
	ssize_t len = 0;
	ssize_t n = 0;
	while ((n = read(fd, buf, 1024))) {
		assert(sb_append_n(sb, buf, n) == n);
		len += n;
	}
	return len;
}
ssize_t sb_to_file(StrBuilder* sb, int fd) {
	struct _StringBuilderChunk* chunk = &sb->root;

	size_t len = 0;
	while (chunk) {
		write(fd, chunk->data, chunk->length);
		len += chunk->length;
		chunk = chunk->next;
	}

	assert(len == sb->length);
	return len;
}
void _sb_deinit_chunk(IAllocator* allocator, struct _StringBuilderChunk* chunk) {
	if (!chunk) { return; }
	_sb_deinit_chunk(allocator, chunk->next);
	FatPtr block = {
		.ptr = chunk, 
		.size = sizeof(struct _StringBuilderChunk) + chunk->capacity
	};
	a_deallocate(allocator, block);
}
void sb_deinit(StrBuilder* sb) {
	struct _StringBuilderChunk* chunk = &sb->root;
	_sb_deinit_chunk(sb->allocator, chunk->next);
	FatPtr block = {
		.ptr = sb->root.data,
		.size = sb->root.capacity
	};
	a_deallocate(sb->allocator, block);
}
String sb_to_str(StrBuilder* sb, IAllocator* allocator) {
	String res = { 0 };
	FatPtr block = a_allocate(allocator, sb->length + 1);

	if (block_is_null(block)) { return res; }
	res.data = block.ptr;

	struct _StringBuilderChunk* chunk = &sb->root;
	while (chunk) {
		memcpy(res.data + res.length, chunk->data, chunk->length);
		res.length += chunk->length;
		chunk = chunk->next;
	}
	res.data[res.length] = '\0';
	assert(res.length == (int)sb->length);

	return res;
}
String sb_range(StrBuilder* sb, IAllocator* allocator, size_t start, size_t end);
String str_from_n(IAllocator* allocator, const char* cstr, size_t n) {
	FatPtr block = a_allocate(allocator, n + 1);
	if (block_is_null(block)) { return (String){ 0 }; }

	String str = {
		.data = block.ptr,
		.length = n,
		.allocator = allocator,
	};
	memcpy(str.data, cstr, n);
	str.data[n] = '\0';
	return str;
}
void str_deinit(String* str) {
	if (!str->data) { return; }
	FatPtr block = {
		.ptr = str->data,
		.size = str->length + 1,
	};
	a_deallocate(str->allocator, block);
	str->length = 0;
	str->data = NULL;
	str->allocator = NULL;
}
SView sv_from_n(const char* cstr, size_t n) {
	return (SView){
		.data = (void*)cstr,
		.length = n,
	};
}
bool _sview_next_split_iter(void* ptr, int32_t* counter, uint32_t size, void* out) {
	char split_val = (char)size;
	SView* sv = ptr;
	SView* sv_out = out;
	for (; (*counter) < (int32_t)sv->length; ++(*counter)) {
		if (sv->data[*counter] != split_val) { break; }
	}

	sv_out->data = sv->data + *counter;
	int32_t start = *counter;
	for (; (*counter) < (int32_t)sv->length; ++(*counter)) {
		if (sv->data[*counter] == split_val) {
			sv_out->length = (*counter) - start;
			return true;
		}
	}
	sv_out->length = (*counter) - start;
	return start != *counter;
}
IIter sv_iterator(SView* sv, char split_val) {
	return (IIter) {
		.counter = 0,
		.size = split_val,
		.ptr = sv,
		.vtab = {
			.next = _sview_next_split_iter,
		},
	};
}
int64_t sv_to_ll(SView sv, bool* success) {
	char* endptr = NULL;
	int64_t ret = strtoll(sv.data, &endptr, 10);
	if ((uintptr_t)sv.data + sv.length != (uintptr_t)endptr) {
		if (success) {
			*success = false;
		} else {
			assert(0 && "can't convert a non intiger string to int");
		}
	}
	if (success) { *success = true; }
	return ret;
}
double sv_to_lf(SView sv, bool* success) {
	char* endptr = NULL;
	char buf[512] = { 0 };
	memcpy(buf, sv.data, sv.length);
	double ret = strtold(buf, &endptr);
	if ((uintptr_t)sv.data + sv.length != (uintptr_t)endptr) {
		if (success) {
			*success = false;
		} else {
			assert(0 && "can't convert a non double string to double");
		}
	}
	if (success) { *success = true; }
	return ret;
}
SView sv_empty(void) {
	return (SView){
		.data = NULL,
		.length = 0
	};
}
bool sv_is_empty(SView sv) {
	return !sv.length || !sv.data;
}
SView sv_head(SView sv, int n) {
	return (SView) {
		.data = sv.data,
		.length = n,
	};
}
SView sv_tail(SView sv, int n) {
	if (sv.length <= n) {
		return sv_empty();
	}

	return (SView) {
		.data = sv.data + n,
		.length = sv.length - n,
	};
}
SView sv_trim_l(SView sv) {
	int i = 0;
	for (; i < sv.length && isspace(sv.data[i]); ++i);
	return sv_tail(sv, i);
}
SView sv_trim_r(SView sv) {
	int i = sv.length - 1;
	for (; i >= 0 && isspace(sv.data[i]); --i);
	return sv_head(sv, i + 1);
}
SView sv_trim(SView sv) {
	return sv_trim_r(sv_trim_l(sv));
}
int sv_count(SView sv, char c) {
	int n = 0;
	for (int i = 0; i < sv.length; ++i) {
		if (sv.data[i] == c) { ++n; }
	}
	return n;
}
bool sv_split_by(SView in, SView seq, SView* before, SView* after) {
	if (!before && !after) { return false; }
	
	if (before) { *before = in; }
	memset(after, 0, sizeof(*after));
	if (in.length < seq.length) { return false; }

	int i;
	for (i = 0; i < in.length - seq.length; ++i) {
		if (sv_expect(sv_tail(in, i), seq)) { break; }
	}

	if (before) { *before = sv_head(in, i); }
	if (after) { *after = sv_tail(in, i + seq.length); }
	return true;
}
bool sv_expect(SView sv, SView to_expect) {
	SView sv1 = {
		.data = sv.data,
		.length = to_expect.length,
	};
	return sv_eq(sv1, to_expect);
}
bool sv_eq(SView sv1, SView sv2) {
	if (sv1.length != sv2.length) { return false; }
	for (int i = 0; i < sv1.length; ++i) {
		if (sv1.data[i] != sv2.data[i]) { return false; }
	}
	return true;
}
bool sv_contains(SView sv, SView to_contain) {
	if (to_contain.length > sv.length) { return false; }
	for (int i = 0; i < sv.length - to_contain.length; ++i) {
		if (sv_expect(sv_tail(sv, i), to_contain)) { return true; }
	}
	return false;
}

#define _CYX_HASH_TRY_ATTEMPTS 50

static uint64_t __HASH_SEED = 0x3141592653589793ull;
void hash_set_seed(uint64_t seed) { __HASH_SEED = seed; }

#if 1 // hash functions taken from stb hashmap implementation
#define STBDS_SIPHASH_C_ROUNDS 1
#define STBDS_SIPHASH_D_ROUNDS 1
#define STBDS_SIZE_T_BITS           ((sizeof (uint64_t)) * 8)
#define STBDS_ROTATE_LEFT(val, n)   (((val) << (n)) | ((val) >> (STBDS_SIZE_T_BITS - (n))))
#define STBDS_ROTATE_RIGHT(val, n)  (((val) >> (n)) | ((val) << (STBDS_SIZE_T_BITS - (n))))
static uint64_t _hash_bytes(void* bytes, uint64_t size) {
	uint8_t* d = (void*)bytes;
	uint64_t i, j;
	uint64_t v0, v1, v2, v3, data;

	// hash that works on 32- or 64-bit registers without knowing which we have
	// (computes different results on 32-bit and 64-bit platform)
	// derived from siphash, but on 32-bit platforms very different as it uses 4 32-bit state not 4 64-bit
	v0 = ((((size_t) 0x736f6d65 << 16) << 16) + 0x70736575) ^  __HASH_SEED;
	v1 = ((((size_t) 0x646f7261 << 16) << 16) + 0x6e646f6d) ^ ~__HASH_SEED;
	v2 = ((((size_t) 0x6c796765 << 16) << 16) + 0x6e657261) ^  __HASH_SEED;
	v3 = ((((size_t) 0x74656462 << 16) << 16) + 0x79746573) ^ ~__HASH_SEED;

#define STBDS_SIPROUND() do {                   \
	v0 += v1; v1 = STBDS_ROTATE_LEFT(v1, 13);  v1 ^= v0; v0 = STBDS_ROTATE_LEFT(v0,STBDS_SIZE_T_BITS/2); \
	v2 += v3; v3 = STBDS_ROTATE_LEFT(v3, 16);  v3 ^= v2;                                                 \
	v2 += v1; v1 = STBDS_ROTATE_LEFT(v1, 17);  v1 ^= v2; v2 = STBDS_ROTATE_LEFT(v2,STBDS_SIZE_T_BITS/2); \
	v0 += v3; v3 = STBDS_ROTATE_LEFT(v3, 21);  v3 ^= v0;                                                 \
} while (0)

	for (i = 0; i + sizeof(uint64_t) <= size; i += sizeof(uint64_t), d += sizeof(uint64_t)) {
		data = d[0] | (d[1] << 8) | (d[2] << 16) | (d[3] << 24);
		data |= (size_t) (d[4] | (d[5] << 8) | (d[6] << 16) | (d[7] << 24)) << 16 << 16; // discarded if size_t == 4

		v3 ^= data;
		for (j = 0; j < STBDS_SIPHASH_C_ROUNDS; ++j) {
			STBDS_SIPROUND();
		}
		v0 ^= data;
	}

	data = size << (STBDS_SIZE_T_BITS - 8);
	switch (size - i) {
		case 7: data |= ((size_t) d[6] << 24) << 24; // fall through
		case 6: data |= ((size_t) d[5] << 20) << 20; // fall through
		case 5: data |= ((size_t) d[4] << 16) << 16; // fall through
		case 4: data |= (d[3] << 24); // fall through
		case 3: data |= (d[2] << 16); // fall through
		case 2: data |= (d[1] << 8); // fall through
		case 1: data |= d[0]; // fall through
		case 0: break;
	}
	v3 ^= data;
	for (j = 0; j < STBDS_SIPHASH_C_ROUNDS; ++j) {
		STBDS_SIPROUND();
	}
	v0 ^= data;
	v2 ^= 0xff;
	for (j = 0; j < STBDS_SIPHASH_D_ROUNDS; ++j) {
		STBDS_SIPROUND();
	}

	return v1^v2^v3;
}
static uint64_t _hash_str(char* str, int64_t size) {
	size_t hash = __HASH_SEED;
	for (int i = 0; i < size; ++i) {
		hash = STBDS_ROTATE_LEFT(hash, 9) + str[i];
	}

	hash ^= __HASH_SEED;
	hash = (~hash) + (hash << 18);
	hash ^= hash ^ STBDS_ROTATE_RIGHT(hash,31);
	hash = hash * 21;
	hash ^= hash ^ STBDS_ROTATE_RIGHT(hash,11);
	hash += (hash << 6);
	hash ^= STBDS_ROTATE_RIGHT(hash,22);
	return hash + __HASH_SEED;
}
#undef STBDS_SIPHASH_C_ROUNDS
#undef STBDS_SIPHASH_D_ROUNDS
#undef STBDS_SIZE_T_BITS
#undef STBDS_ROTATE_LEFT
#undef STBDS_ROTATE_RIGHT
#endif // 1

struct _HashmapChunk* _hashmap_get_slot(void* hm, void* key, size_t size, size_t key_size) {
	assert(hm != NULL);

	struct _HashmapHeader* header = (struct _HashmapHeader*)hm - 1;
	struct _HashmapChunk* chunks = (void*)((uint8_t*)hm + size * header->capacity);

	uint64_t hash = _hash_bytes(key, key_size);
	struct _HashmapChunk* first_free = NULL;
	for (int i = 0; i < _CYX_HASH_TRY_ATTEMPTS; ++i) {
		uint64_t probe = (hash + (i * (i + 1)) / 2) % header->capacity;
		struct _HashmapChunk* chunk = &chunks[probe];
		if (chunk->taken && !chunk->dead) {
			void* k = (uint8_t*)hm + chunk->pos * size;
			if (!memcmp(k, key, key_size)) {
				return chunk;
			}
		} else {
			if (!first_free) { first_free = chunk; }
			if (!chunk->dead) { break; }
		}
	}
	return first_free;
}
void _hashmap_init(void** hm_ptr, IAllocator* allocator, size_t size, size_t capacity) {
	if (!capacity) { capacity = CYX_HM_BASE_SIZE; }

	size_t to_allocate = sizeof(struct _HashmapHeader) + capacity * size + capacity * sizeof(struct _HashmapChunk);
	FatPtr block = a_allocate(allocator, to_allocate);
	assert(!block_is_null(block));
	struct _HashmapHeader* header = block.ptr;
	memset(header, 0, to_allocate);
	header->allocator = allocator;
	header->capacity = capacity;
	header->length = 0;
	*hm_ptr = (void*)(header + 1);
}
void _hashmap_expand(void** hm_ptr, size_t size, size_t key_size, size_t value_size, size_t offset) {
	assert(*hm_ptr && "should never happen");

	struct _HashmapHeader* old_header = (struct _HashmapHeader*)*(hm_ptr) - 1;
	if (old_header->length * 1000 < old_header->capacity * 667) { return; }
	void* old_hm = *hm_ptr;

	_hashmap_init(hm_ptr, old_header->allocator, size, old_header->capacity << 1);
	struct _HashmapHeader* header = (struct _HashmapHeader*)*(hm_ptr) - 1;
	for (int i = 0; i < hm_len(old_hm); ++i) {
		void* key = (void*)((uint8_t*)old_hm + i * size);

		struct _HashmapChunk* chunk = _hashmap_get_slot(*hm_ptr, key, size, key_size);
		if (chunk->dead || !(chunk->taken || chunk->dead)) {
			chunk->pos = header->length++;
			chunk->taken = 1;
			chunk->dead = 0;
			uint8_t* k = (uint8_t*)*hm_ptr + size * chunk->pos;
			memcpy(k, key, key_size);
			memcpy(k + offset, (uint8_t*)key + offset, value_size);
		} else if (chunk->taken && !chunk->dead) {
			memcpy((uint8_t*)*hm_ptr + size * chunk->pos + offset, (uint8_t*)key + offset, value_size);
		}
	}

	a_deallocate(old_header->allocator, (FatPtr) {
			.ptr = old_header,
			.size = sizeof(struct _HashmapHeader) + (size + sizeof(struct _HashmapChunk)) * old_header->capacity
	});
}
void _hashmap_put(void** hm_ptr, void* key, void* value, size_t size, size_t key_size, size_t value_size, size_t offset) {
	if (!*hm_ptr) {
		_hashmap_init(hm_ptr, NULL, size, 0);
	}

	_hashmap_expand(hm_ptr, size, key_size, value_size, offset);
	struct _HashmapHeader* header = (struct _HashmapHeader*)*hm_ptr - 1;
	struct _HashmapChunk* chunk = _hashmap_get_slot(*hm_ptr, key, size, key_size);
	assert(chunk && "unable to find slot for value");
	if (chunk->dead || !(chunk->taken || chunk->dead)) {
		chunk->pos = header->length++;
		chunk->taken = 1;
		chunk->dead = 0;
		uint8_t* k = (uint8_t*)*hm_ptr + size * chunk->pos;
		memcpy(k, key, key_size);
		memcpy(k + offset, value, value_size);
	} else if (chunk->taken && !chunk->dead) {
		memcpy((uint8_t*)*hm_ptr + size * chunk->pos + offset, value, value_size);
	}
}
void* _hashmap_get_value(void* hm, void* key, size_t size, size_t key_size, size_t offset) {
	if (!hm) { return NULL; }
	struct _HashmapChunk* chunk = _hashmap_get_slot(hm, key, size, key_size);
	if (!chunk || !chunk->taken || chunk->dead) { return NULL; }
	return (uint8_t*)hm + chunk->pos * size + offset;
}
void _hashmap_remove(void* hm, void* key, size_t size, size_t key_size) {
	if (!hm) { return; }

	struct _HashmapHeader* header = (struct _HashmapHeader*)hm - 1;
	if (header->length <= 0) { return; } 
	struct _HashmapChunk* chunk = _hashmap_get_slot(hm, key, size, key_size);
	if (!chunk || chunk->dead || !chunk->taken) { return; }

	if (chunk->pos != header->length - 1) {
		void* other_key = (uint8_t*)hm + size * (header->length - 1);

		struct _HashmapChunk* other_chunk = _hashmap_get_slot(hm, other_key, size, key_size);
		other_chunk->pos = chunk->pos;

		memcpy((uint8_t*)hm + size * chunk->pos, other_key, size);
		memset(other_key, 0, size);
	}

	chunk->taken = 0;
	chunk->dead = 1;
	--header->length;
}
void* _hashmap_copy(void* hm, IAllocator* allocator, size_t size, size_t key_size, size_t value_size, size_t offset) {
	struct _HashmapHeader* header = (struct _HashmapHeader*)hm - 1;
	void* ret = NULL;
	_hashmap_init(&ret, allocator, size, header->capacity);
	header = (struct _HashmapHeader*)ret - 1;
	for (int i = 0; i < hm_len(hm); ++i) {
		void* key = (void*)((uint8_t*)hm + i * size);

		struct _HashmapChunk* chunk = _hashmap_get_slot(ret, key, size, key_size);
		chunk->dead = 0;
		chunk->taken = 1;
		chunk->pos = header->length++;
		uint8_t* k = (uint8_t*)ret + chunk->pos * size;
		memcpy(k, key, key_size);
		memcpy(k + offset, (uint8_t*)key + offset, value_size);
	}
	return ret;
}
bool _hashmap_iter_next(void* hm, int32_t* counter, uint32_t size, void* out) {
	if (*counter / size >= (uint32_t)hm_len(hm)) {
		return false;
	}
	memcpy(out, (uint8_t*)hm + *counter, size);
	*counter += size;
	return true;
}
IIter _hashmap_iterator(void* hm, int size) {
	return (IIter) {
		.ptr = hm,
		.counter = 0,
		.size = size,
		.vtab = {
			.next = _hashmap_iter_next,
		},
	};
}
void _hashmap_deinit(void** hm_ptr, size_t size) {
	if (*(hm_ptr) == NULL) { return; }
	struct _HashmapHeader* header = (struct _HashmapHeader*)*(hm_ptr) - 1;
	FatPtr block = {
		.ptr = header,
		.size = sizeof(struct _HashmapHeader) + header->capacity * (size + sizeof(struct _HashmapChunk)),
	};
	a_deallocate(header->allocator, block);
	*(hm_ptr) = NULL;
}

struct _HashsetChunk* _hashset_get_slot(void* hs, void* value, size_t size) {
	assert(hs != NULL);

	struct _HashsetHeader* header = (struct _HashsetHeader*)hs - 1;
	struct _HashsetChunk* chunks = (void*)((uint8_t*)hs + size * header->capacity);

	struct _HashsetChunk* first_found = NULL;
	uint64_t hash = _hash_bytes(value, size);
	for (int i = 0; i < _CYX_HASH_TRY_ATTEMPTS; ++i) {
		uint64_t probe = (hash + (i * (i + 1)) / 2) % header->capacity;
		struct _HashsetChunk* chunk = chunks + probe;
		if (chunk->taken && !chunk->dead) {
			void* v = (uint8_t*)hs + size * chunk->pos;
			if (!memcmp(v, value, size)) {
				return chunk;
			}
		} else {
			if (!first_found) { first_found = chunk; }
			if (!chunk->dead) { break; }
		}
	}

	return first_found;
}
void _hashset_init(void** hs_ptr, IAllocator* allocator, size_t size, size_t capacity) {
	assert(hs_ptr && "passed NULL to init which shouldn't be possible");

	if (capacity <= 0) { capacity = CYX_HS_BASE_SIZE; }
	size_t to_allocate = sizeof(struct _HashsetHeader) + (sizeof(struct _HashsetChunk) + size) * capacity;
	FatPtr block = a_allocate(allocator, to_allocate);
	assert(!block_is_null(block));
	
	struct _HashsetHeader* header = block.ptr;
	memset(header, 0, to_allocate);
	header->allocator = allocator;
	header->capacity = capacity;
	header->length = 0;
	*hs_ptr = header + 1;
}
void _hashset_expand(void** hs_ptr, size_t size) {
	assert(hs_ptr && "passed NULL to init which shouldn't be possible");
	if (!*hs_ptr) { 
		_hashset_init(hs_ptr, NULL, size, 0);
		return;
	}

	struct _HashsetHeader* header = (struct _HashsetHeader*)*hs_ptr - 1;
	if (header->length * 1000 < header->capacity * 667) { return; }

	void* hs = *hs_ptr;
	_hashset_init((void**)hs_ptr, header->allocator, size, header->capacity << 1);
	struct _HashsetHeader* new_header = (struct _HashsetHeader*)*hs_ptr - 1;
	for (int i = 0; i < header->length; ++i) {
		void* value = (uint8_t*)hs + size * i;
		struct _HashsetChunk* chunk = _hashset_get_slot(*hs_ptr, value, size);

		chunk->pos = new_header->length++;
		chunk->taken = 1;
		chunk->dead = 0;
		uint8_t* v = (uint8_t*)*hs_ptr + size * chunk->pos;
		memcpy(v, value, size);
	}

	a_deallocate(header->allocator, (FatPtr){
		.ptr = header,
		.size = sizeof(struct _HashsetHeader) + (sizeof(struct _HashsetChunk) + size) * header->capacity,
	});
}
void _hashset_add_value(void** hs_ptr, void* value, size_t size) {
	_hashset_expand(hs_ptr, size);

	struct _HashsetChunk* chunk = _hashset_get_slot(*hs_ptr, value, size);
	assert(chunk);
	if (!chunk->taken || chunk->dead) {
		struct _HashsetHeader* header = (struct _HashsetHeader*)*hs_ptr - 1;
		chunk->pos = header->length++;
		chunk->taken = 1;
		chunk->dead = 0;
		void* v = (uint8_t*)*hs_ptr + size * chunk->pos;
		memcpy(v, value, size);
	}
}
bool _hashset_contains_value(void* hs, void* value, size_t size) {
	if (!hs) { return false; }
	struct _HashsetChunk* chunk = _hashset_get_slot(hs, value, size);
	return chunk && chunk->taken && !chunk->dead;
}
void _hashset_remove_value(void* hs, void* value, size_t size) {
	if (!hs) { return; }

	struct _HashsetHeader* header = (struct _HashsetHeader*)hs - 1;
	if (header->length <= 0) { return; }
	struct _HashsetChunk* chunk = _hashset_get_slot(hs, value, size);
	if (!chunk || !chunk->taken || chunk->dead) { return; }
	
	if (chunk->pos != header->length - 1) {
		void* v = (uint8_t*)hs + (header->length - 1) * size;

		struct _HashsetChunk* other_chunk = _hashset_get_slot(hs, v, size);
		other_chunk->pos = chunk->pos;

		memcpy((uint8_t*)hs + size * chunk->pos, v, size);
		memset(v, 0, size);
	}

	chunk->taken = 0;
	chunk->dead = 1;
	--header->length;
}
bool _hashset_iter_next(void* hs, int32_t* counter, uint32_t size, void* out) {
	if (*counter / size >= (uint32_t)hs_len(hs)) {
		return false;
	}
	memcpy(out, (uint8_t*)hs + *counter, size);
	*counter += size;
	return true;
}
IIter _hashset_iterator(void* hs, int size) {
	return (IIter) {
		.ptr = hs,
		.counter = 0,
		.size = size,
		.vtab = {
			.next = _hashset_iter_next,
		},
	};
}
void _hashset_deinit(void** hs_ptr, size_t size) {
	if (!hs_ptr || !*hs_ptr) { return; }

	struct _HashsetHeader* header = (struct _HashsetHeader*)*hs_ptr - 1;
	a_deallocate(header->allocator, (FatPtr) {
		.ptr = header,
		.size = sizeof(struct _HashsetHeader) + size * header->capacity,
	});
}

struct _HashmapChunk* _string_hashmap_get_slot(void* shm, SView key, size_t size) {
	assert(shm != NULL);

	struct _HashmapHeader* header = (struct _HashmapHeader*)shm - 1;
	struct _HashmapChunk* chunks = (void*)((uint8_t*)shm + size * header->capacity);

	uint64_t hash = _hash_str(key.data, key.length);
	struct _HashmapChunk* first_free = NULL;
	for (int i = 0; i < _CYX_HASH_TRY_ATTEMPTS; ++i) {
		uint64_t probe = (hash + (i * (i + 1)) / 2) % header->capacity;
		struct _HashmapChunk* chunk = &chunks[probe];
		if (chunk->taken && !chunk->dead) {
			SView* k = (void*)((uint8_t*)shm + chunk->pos * size);
			if (sv_eq(key, *k)) {
				return chunk;
			}
		} else {
			if (!first_free) { first_free = chunk; }
			if (!chunk->dead) { break; }
		}
	}
	return first_free;
}
IAllocator* shm_get_allocator(void* shm) {
	struct _HashmapHeader* header = (struct _HashmapHeader*)shm - 1;
	return header->allocator;
}
void _string_hashmap_init(void** shm_ptr, IAllocator* allocator, size_t size, size_t capacity) {
	if (!capacity) { capacity = CYX_HM_BASE_SIZE; }

	size_t to_allocate = sizeof(struct _HashmapHeader) + capacity * size + capacity * sizeof(struct _HashmapChunk);
	FatPtr block = a_allocate(allocator, to_allocate);
	assert(!block_is_null(block));
	struct _HashmapHeader* header = block.ptr;
	memset(header, 0, to_allocate);
	header->allocator = allocator;
	header->capacity = capacity;
	header->length = 0;
	*shm_ptr = (void*)(header + 1);
}
void _string_hashmap_expand(void** shm_ptr, size_t size, size_t value_size, size_t offset) {
	assert(*shm_ptr && "should never happen");

	struct _HashmapHeader* old_header = (struct _HashmapHeader*)*shm_ptr - 1;
	if (old_header->length * 1000 < old_header->capacity * 667) { return; }
	void* old_hm = *shm_ptr;

	_string_hashmap_init(shm_ptr, old_header->allocator, size, old_header->capacity << 1);
	struct _HashmapHeader* header = (struct _HashmapHeader*)*shm_ptr - 1;
	for (int i = 0; i < hm_len(old_hm); ++i) {
		SView* key = (void*)((uint8_t*)old_hm + i * size);

		struct _HashmapChunk* chunk = _string_hashmap_get_slot(*shm_ptr, *key, size);
		if (chunk->dead || !(chunk->taken || chunk->dead)) {
			chunk->pos = header->length++;
			chunk->taken = 1;
			chunk->dead = 0;
			uint8_t* k = (uint8_t*)*shm_ptr + size * chunk->pos;
			memcpy(k, key, sizeof(SView));
			memcpy(k + offset, (uint8_t*)key + offset, value_size);
		} else if (chunk->taken && !chunk->dead) {
			memcpy((uint8_t*)*shm_ptr + size * chunk->pos + offset, (uint8_t*)key + offset, value_size);
		}
	}

	a_deallocate(old_header->allocator, (FatPtr) {
			.ptr = old_header,
			.size = sizeof(struct _HashmapHeader) + (size + sizeof(struct _HashmapChunk)) * old_header->capacity
	});
}
void _string_hashmap_put(void** shm_ptr, SView key, void* value, size_t size, size_t value_size, size_t offset) {
	if (!*shm_ptr) {
		_string_hashmap_init(shm_ptr, NULL, size, 0);
	}

	_string_hashmap_expand(shm_ptr, size, value_size, offset);
	struct _HashmapChunk* chunk = _string_hashmap_get_slot(*shm_ptr, key, size);
	assert(chunk && "unable to find slot for value");
	if (chunk->dead || !(chunk->taken || chunk->dead)) {
		struct _HashmapHeader* header = (struct _HashmapHeader*)*shm_ptr - 1;

		chunk->pos = header->length++;
		chunk->taken = 1;
		chunk->dead = 0;

		uint8_t* k = (uint8_t*)*shm_ptr + size * chunk->pos;
		memcpy(k, &key, sizeof(SView));
		memcpy(k + offset, value, value_size);
	} else if (chunk->taken && !chunk->dead) {
		memcpy((uint8_t*)*shm_ptr + size * chunk->pos + offset, value, value_size);
	}
}
void* _string_hashmap_get_value(void* shm, SView key, size_t size, size_t offset) {
	if (!shm) { return NULL; }
	struct _HashmapChunk* chunk = _string_hashmap_get_slot(shm, key, size);
	if (!chunk || !chunk->taken || chunk->dead) { return NULL; }
	return (uint8_t*)shm + chunk->pos * size + offset;
}
void _string_hashmap_remove(void* shm, SView key, size_t size) {
	if (!shm) { return; }

	struct _HashmapHeader* header = (struct _HashmapHeader*)shm - 1;
	if (header->length <= 0) { return; } 
	struct _HashmapChunk* chunk = _string_hashmap_get_slot(shm, key, size);
	if (!chunk || chunk->dead || !chunk->taken) { return; }

	if (chunk->pos != header->length - 1) {
		SView* other_key = (void*)((uint8_t*)shm + size * (header->length - 1));

		struct _HashmapChunk* other_chunk = _string_hashmap_get_slot(shm, *other_key, size);
		other_chunk->pos = chunk->pos;

		memcpy((uint8_t*)shm + size * chunk->pos, other_key, size);
		memset(other_key, 0, size);
	}

	chunk->taken = 0;
	chunk->dead = 1;
	--header->length;
}
void* _string_hashmap_copy(void* shm, IAllocator* allocator, size_t size, size_t value_size, size_t offset) {
	struct _HashmapHeader* header = (struct _HashmapHeader*)shm - 1;
	void* ret = NULL;
	_hashmap_init(&ret, allocator, size, header->capacity);
	header = (struct _HashmapHeader*)ret - 1;
	for (int i = 0; i < shm_len(shm); ++i) {
		SView* key = (void*)((uint8_t*)shm + i * size);

		struct _HashmapChunk* chunk = _string_hashmap_get_slot(ret, *key, size);
		chunk->dead = 0;
		chunk->taken = 1;
		chunk->pos = header->length++;

		uint8_t* k = (uint8_t*)ret + chunk->pos * size;
		memcpy(k, key, sizeof(SView));
		memcpy(k + offset, (uint8_t*)key + offset, value_size);
	}
	return ret;
}
bool _string_hashmap_iter_next(void* shm, int32_t* counter, uint32_t size, void* out) {
	if (*counter / size >= (uint32_t)shm_len(shm)) {
		return false;
	}
	memcpy(out, (uint8_t*)shm + *counter, size);
	*counter += size;
	return true;
}
IIter _string_hashmap_iterator(void* shm, size_t size) {
	return (IIter) {
		.ptr = shm,
		.counter = 0,
		.size = size,
		.vtab = {
			.next = _hashmap_iter_next,
		},
	};
}
void _string_hashmap_deinit(void** shm_ptr, size_t size) {
	if (*(shm_ptr) == NULL) { return; }
	struct _HashmapHeader* header = (struct _HashmapHeader*)*shm_ptr - 1;
	FatPtr block = {
		.ptr = header,
		.size = sizeof(struct _HashmapHeader) + header->capacity * (size + sizeof(struct _HashmapChunk)),
	};
	a_deallocate(header->allocator, block);
	*shm_ptr = NULL;
}

#endif // CYLIBX_IMPLEMENTATION

#endif // _CYLIBX_H_
