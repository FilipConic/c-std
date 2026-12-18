#ifndef _TRIBULIB_H_
#define _TRIBULIB_H_

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

// #define TRIBULIB_IMPLEMENTATION
// #define TRIBULIB_DEBUG

#define TODO() do { \
	fprintf(stderr, "%s:%d: [ TODO ]:\t%s not implemented\n", __FILE__, __LINE__, __func__); \
	abort(); \
} while(0)
#define TODO_MSG(msg) do { \
	fprintf(stderr, "%s:%d: [ TODO ]:\t"msg"\n", __FILE__, __LINE__); \
	abort(); \
} while(0)

#define align_8byte(n) ((((n) + 7) >> 3) << 3)
#ifdef TRIBULIB_DEBUG
#define INDENT(n) do { \
	for (int i = 0; i < (n); ++i) printf("    "); \
} while(0)
#endif // TRIBULIB_DEBUG

/*
 * block pointer, a.k.a. fat pointer
 */

typedef struct _FatPointer {
	void* ptr;
	size_t size;
} FatPtr;

#define null_block() ((FatPtr){ .ptr = NULL, .size = 0 })
#define block_unwrap(block) ((block)->ptr != NULL && (block)->size != 0 ? (block)->ptr : \
		(fprintf(stderr, "%s:%d: ERROR:\ttrying to unwrap a null block\n", __FILE__, __LINE__), abort(), NULL))
#define block_is_null(block) ((block).ptr == NULL)

/*
 * allocator interface
 */

typedef struct _AllocatorInterface {
	void* ptr;
	struct {
		FatPtr (*allocate)(void* allocator, size_t size);
		bool (*reallocate)(void* allocator, FatPtr* block, size_t size);
		void (*deallocate)(void* allocator, FatPtr block);
		bool (*owns)(void* allocator, FatPtr block);
		void (*deinit)(void* allocator);
#ifdef TRIBULIB_DEBUG
		void (*dump)(void* allocator, int indent);
#endif // TRIBULIB_DEBUG
	} vtab;
} IAllocator;

FatPtr a_allocate(IAllocator* allocator, size_t size);
bool a_reallocate(IAllocator* allocator, FatPtr* block, size_t size);
void a_deallocate(IAllocator* allocator, FatPtr block);
bool a_owns(IAllocator* allocator, FatPtr block);
void a_deinit(IAllocator* allocator);
#ifdef TRIBULIB_DEBUG
void a_dump(IAllocator* allocator, int indent);
#endif // TRIBULIB_DEBUG

/*
 * linear allocator interface
 */

typedef struct _LinearMarker {
	uint32_t depth;
	uint32_t offset;
} LinearMarker;

typedef struct _LinearAllocatorInterface {
	IAllocator base;
	struct {
		LinearMarker (*set_marker)(void* allocator);
		void (*reset_marker)(void* allocator, LinearMarker marker);
		void (*clear)(void* allocator);
	} vtab;
} ILinearAllocator;

LinearMarker la_set_marker(ILinearAllocator* allocator);
void la_reset_marker(ILinearAllocator* allocator, LinearMarker marker);
void la_clear(ILinearAllocator* allocator);

/*
 * null allocator
 */

typedef void* NullAllocator;

FatPtr null_allocate(void* null_alloc, size_t size);
bool null_reallocate(void* null_alloc, FatPtr* block, size_t size);
void null_deallocate(void* null_alloc, FatPtr block);
bool null_owns(void* null_alloc, FatPtr block);
IAllocator null_allocator(void);

/*
 * stack allocator
 */

struct _StackAllocatorBase {
	uint32_t capacity;
	uint32_t offset;
};

typedef uint8_t StackAllocator;
#define stack_init(stack) do { \
	struct _StackAllocatorBase* _header = (void*)stack; \
	_header->capacity = sizeof(stack) / sizeof(*(stack)); \
	_header->offset = sizeof(uint32_t) << 1; \
} while(0)

FatPtr stack_allocate(void* stack, size_t size);
bool stack_reallocate(void* stack, FatPtr* block, size_t size);
void stack_deallocate(void* stack, FatPtr block);
bool stack_owns(void* stack, FatPtr block);
IAllocator stack_allocator(StackAllocator* stack);

LinearMarker stack_set_marker(void* stack);
void stack_reset_marker(void* stack, LinearMarker marker);
void stack_clear(void* stack);
ILinearAllocator stack_linear_allocator(StackAllocator* stack);

/*
 * arena allocator
 */

#define ARENA_BASE_SIZE 8192

typedef struct _ArenaAllocator {
	uint32_t offset;
	uint32_t capacity;
	struct _ArenaAllocator* next;
} ArenaAllocator;

ArenaAllocator* arena_init(size_t base_capacity);
FatPtr arena_allocate(void* arena, size_t size);
bool arena_reallocate(void* arena, FatPtr* block, size_t size);
void arena_deallocate(void* arena, FatPtr block);
bool arena_owns(void* arena, FatPtr block);
void arena_deinit(void* arena);
IAllocator arena_allocator(ArenaAllocator* arena);

LinearMarker arena_set_marker(void* arena);
void arena_reset_marker(void* arena, LinearMarker marker);
void arena_clear(void* arena);
ILinearAllocator arena_linear_allocator(ArenaAllocator* arena);

/*
 * free list allocator
 */

typedef struct _FreeListAllocator {
	IAllocator base;
	void** free_list;
	uint32_t min;
	uint32_t max;
} FreeListAllocator;

FreeListAllocator* free_list_init(IAllocator base, uint32_t min, uint32_t max);
FatPtr free_list_allocate(void* free_list, size_t size);
bool free_list_reallocate(void* free_list, FatPtr* block, size_t size);
void free_list_deallocate(void* free_list, FatPtr block);
bool free_list_owns(void* free_list, FatPtr block);
void free_list_deinit(void* free_list);
IAllocator free_list_allocator(FreeListAllocator* free_list);

/*
 * fallback allocator
 */

typedef struct _FallbackAllocator {
	IAllocator allocator1;
	IAllocator allocator2;
} FallbackAllocator;

FallbackAllocator* fallback_init(IAllocator alloc1, IAllocator alloc2);
FatPtr fallback_allocate(void* fallback, size_t size);
bool fallback_reallocate(void* fallback, FatPtr* block, size_t size);
void fallback_deallocate(void* fallback, FatPtr block);
bool fallback_owns(void* fallback, FatPtr block);
void fallback_deinit(void* fallback);
IAllocator fallback_allocator(FallbackAllocator* fallback);

/*
 ** segregated allocator
 ** size  <= limit -> 1st allocator
 ** size  >  limit -> 2nd allocator
 */

typedef struct _SegregatedAllocator {
	IAllocator allocator1;
	IAllocator allocator2;
	size_t limit;
} SegregatedAllocator;

SegregatedAllocator* segregated_init(IAllocator alloc1, IAllocator alloc2, size_t limit);
FatPtr segregated_allocate(void* segregated, size_t size);
bool segregated_reallocate(void* segregated, FatPtr* block, size_t size);
void segregated_deallocate(void* segregated, FatPtr block);
bool segregated_owns(void* segregated, FatPtr block);
void segregated_deinit(void* segregated);
IAllocator segregated_allocator(SegregatedAllocator* segregated);

/*
 * basic heap allocator
 */

#define HEAP_BASE_SIZE 65536

/*
 ** structure of heap_allocator_t in memory
 **
 ** created using a mmap
 ** next is a new page mmap-ed
 ** 
 ** [        header         ][    chunk    ][.........][chunk ][...][chunk ][...]...
 ** [capacity, counter, next][size, is_free][len(size)][ -||- ][...][ -||- ][...]...
 **                      |
 **                      V
 **                    [header][chunk][...][chunk][...]...
 */

typedef struct _HeapAllocator {
	uint64_t capacity : 60;
	uint8_t counter : 4;
	struct _HeapAllocator* next;
} HeapAllocator;

HeapAllocator* heap_init(void);
FatPtr heap_allocate(void* heap, size_t size);
bool heap_reallocate(void* heap, FatPtr* block, size_t size);
void heap_deallocate(void* heap, FatPtr block);
bool heap_owns(void* heap, FatPtr block);
void heap_deinit(void* heap);
IAllocator heap_allocator(void);

/*
 * libc allocator
 */

FatPtr glibc_allocate(void* _, size_t size);
bool glibc_reallocate(void* _, FatPtr* block, size_t size);
void glibc_deallocate(void* _, FatPtr block);
IAllocator glibc_allocator(void);

/*
 * custom heap (glibc like) allocator
 */

IAllocator main_allocator(void);

///////////////////////////////////////////////////

#ifdef TRIBULIB_IMPLEMENTATION

#include <stdio.h>
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <sys/mman.h>

/*
 * allocator interface
 */

FatPtr a_allocate(IAllocator* allocator, size_t size) {
	if (allocator == NULL) {
		void* ptr = malloc(size);
		return (FatPtr){ .ptr = ptr, .size = size };
	}
	assert(allocator->vtab.allocate && "allocator doesn't contain 'allocate' function");
	return allocator->vtab.allocate(allocator->ptr, size);
}
bool a_reallocate(IAllocator* allocator, FatPtr* block, size_t size) {
	if (allocator == NULL) {
		block->ptr = realloc(block->ptr, size);
		block->size = size;
		return true;
	}
	assert(allocator->vtab.reallocate && "allocator doesn't contain 'reallocate' function");
	return allocator->vtab.reallocate(allocator->ptr, block, size);
}
void a_deallocate(IAllocator* allocator, FatPtr block) {
	if (allocator == NULL) {
		free(block.ptr);
		return;
	}
	assert(allocator->vtab.deallocate && "allocator doesn't contain 'deallocate' function");
	allocator->vtab.deallocate(allocator->ptr, block);
}
bool a_owns(IAllocator* allocator, FatPtr block) {
	assert(allocator != NULL && "allocator can not be NULL in 'owns'");
	assert(allocator->vtab.owns && "allocator doesn't contain 'owns' function");
	return allocator->vtab.owns(allocator->ptr, block);
}
void a_deinit(IAllocator* allocator) {
	assert(allocator != NULL && "allocator can not be NULL in 'deinit'");
	assert(allocator->vtab.deinit && "allocator doesn't contain 'deinit' function");
	allocator->vtab.deinit(allocator->ptr);
}
#ifdef TRIBULIB_DEBUG
void a_dump(IAllocator* allocator, int indent) {
	assert(allocator->vtab.dump && "allocator doesn't contain 'dump' function");
	allocator->vtab.dump(allocator->ptr, indent);
}
#endif // TRIBULIB_DEBUG

/*
 * linear allocator interface
 */

LinearMarker la_set_marker(ILinearAllocator* allocator) {
	assert(allocator->vtab.set_marker && "linear allocator doesn't contain 'set_marker' function");
	return allocator->vtab.set_marker(allocator->base.ptr);
}
void la_reset_marker(ILinearAllocator* allocator, LinearMarker marker) {
	assert(allocator->vtab.set_marker && "linear allocator doesn't contain 'set_marker' function");
	allocator->vtab.reset_marker(allocator->base.ptr, marker);
}
void la_clear(ILinearAllocator* allocator) {
	assert(allocator->vtab.clear && "linear allocator doesn't contain 'clear' function");
	allocator->vtab.clear(allocator->base.ptr);
}

/*
 * null allocator
 */

FatPtr null_allocate(void* null_alloc, size_t size) {
	(void)null_alloc;
	(void)size;
	return null_block();
}
bool null_reallocate(void* null_alloc, FatPtr* block, size_t size) {
	(void)null_alloc;
	(void)size;
	assert(block->size == 0 && block->ptr == NULL && "expected a null block");
	return true;
}
void null_deallocate(void* null_alloc, FatPtr block) {
	(void)null_alloc;
	assert(block.size == 0 && block.ptr == NULL && "expected a null block");
}
bool null_owns(void* null_alloc, FatPtr block) {
	(void)null_alloc;
	return block.ptr == NULL && block.size == 0;
}
#ifdef TRIBULIB_DEBUG
void _null_dump(void* null_alloc, int indent) {
	(void)null_alloc;
	INDENT(indent);
	printf("null: []\n");
}
#endif // TRIBULIB_DEBUG
IAllocator null_allocator(void) {
	return (IAllocator) {
		.ptr = NULL,
		.vtab = {
			.allocate = null_allocate,
			.reallocate = null_reallocate,
			.deallocate = null_deallocate,
			.owns = null_owns,
			.deinit = NULL,
#ifdef TRIBULIB_DEBUG
			.dump = _null_dump,
#endif // TRIBULIB_DEBUG
		},
	};
}

/*
 * stack allocator
 */

FatPtr stack_allocate(void* stack, size_t size) {
	struct _StackAllocatorBase* header = stack;
	assert(header && header->capacity > 0 && "stack needs to be initialized with 'stack_allocator_init' before use");

	size_t aligned_size = align_8byte(size);
	if (header->offset + aligned_size >= header->capacity) {
		return null_block();
	}

	FatPtr block = {
		.ptr = (uint8_t*)stack + header->offset,
		.size = size,
	};
	header->offset += aligned_size;

	return block;
}
bool stack_reallocate(void* stack, FatPtr* block, size_t size) {
	if (!stack_owns(stack, *block)) {
		return false;
	}

	struct _StackAllocatorBase* header = stack;
	assert(header && header->capacity > 0 && "stack needs to be initialized with 'stack_allocator_init' before use");

	size_t aligned_size = align_8byte(block->size);
	if ((uintptr_t)block->ptr + aligned_size == (uintptr_t)stack + header->offset) {
		header->offset = header->offset - aligned_size + align_8byte(size);
		block->size = size;
		return true;
	}

	FatPtr new_block = stack_allocate(stack, size);
	if (block_is_null(new_block)) { return 0; }
	memcpy(new_block.ptr, block->ptr, block->size > size ? size : block->size);

	block->ptr = new_block.ptr;
	block->size = new_block.size;
	
	return true;
}
void stack_deallocate(void* stack, FatPtr block) {
	if (!stack_owns(stack, block)) { return; }

	struct _StackAllocatorBase* header = stack;
	assert(header && header->capacity > 0 && "stack needs to be initialized with 'stack_allocator_init' before use");

	size_t aligned_size = align_8byte(block.size);
	if ((uintptr_t)block.ptr + aligned_size == (uintptr_t)stack + header->offset) {
		header->offset -= aligned_size;
	}
}
bool stack_owns(void* stack, FatPtr block) {
	struct _StackAllocatorBase* header = stack;
	assert(header && header->capacity > 0 && "stack needs to be initialized with 'stack_allocator_init' before use");
	return (uintptr_t)stack + (sizeof(uint32_t) << 1) <= (uintptr_t)block.ptr
		&& (uintptr_t)block.ptr < (uintptr_t)stack + header->offset;
}
#ifdef TRIBULIB_DEBUG
void _stack_dump(void* stack, int indent) {
	struct _StackAllocatorBase* s = stack;
	INDENT(indent);
	printf("stack: [ capacity = %u, offset = %u ]\n", s->capacity, s->offset);
}
#endif // TRIBULIB_DEBUG
IAllocator stack_allocator(StackAllocator* stack) {
	return (IAllocator) {
		.ptr = stack,
		.vtab = {
			.allocate = stack_allocate,
			.reallocate = stack_reallocate,
			.deallocate = stack_deallocate,
			.owns = stack_owns,
			.deinit = NULL,
#ifdef TRIBULIB_DEBUG
			.dump = _stack_dump,
#endif // TRIBULIB_DEBUG
		},
	};
}

LinearMarker stack_set_marker(void* stack) {
	struct _StackAllocatorBase* s = stack;
	return (LinearMarker) { .depth = 0, .offset = s->offset };
}
void stack_reset_marker(void* stack, LinearMarker marker) {
	struct _StackAllocatorBase* s = stack;
	s->offset = marker.offset;
}
void stack_clear(void* stack) {
	struct _StackAllocatorBase* s = stack;
	s->offset = sizeof(*s);
}
ILinearAllocator stack_linear_allocator(StackAllocator* stack) {
	return (ILinearAllocator) {
		.base = stack_allocator(stack),
		.vtab = {
			.set_marker = stack_set_marker,
			.reset_marker = stack_reset_marker,
			.clear = stack_clear,
		},
	};
}

/*
 * arena allocator
 */

ArenaAllocator* arena_init(size_t base_capacity) {
	ArenaAllocator* arena = mmap(NULL, base_capacity ? base_capacity : ARENA_BASE_SIZE, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

	arena->offset = sizeof(ArenaAllocator);
	arena->capacity = ARENA_BASE_SIZE;
	arena->next = NULL;

	return arena;
}
ArenaAllocator* _arena_init(size_t prev_capacity, size_t size) {
	size_t cap = prev_capacity ? prev_capacity : ARENA_BASE_SIZE;
	while ((cap <<= 1) < size);

	ArenaAllocator* arena = mmap(NULL, cap, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
	
	arena->offset = sizeof(ArenaAllocator);
	arena->capacity = cap;
	arena->next = NULL;

	return arena;
}
FatPtr arena_allocate(void* arena, size_t size) {
	ArenaAllocator* a = arena;
	size_t aligned_size = align_8byte(size);
	if (a->offset + aligned_size >= a->capacity) {
		a->next = _arena_init(a->capacity, size);
		return arena_allocate(a->next, size);
	}

	void* ret = (uint8_t*)arena + a->offset;
	a->offset += aligned_size;

	return (FatPtr) {
		.ptr = ret,
		.size = size
	};
}
bool arena_reallocate(void* arena, FatPtr* block, size_t size) {
	ArenaAllocator* a = arena;
	size_t aligned_size = align_8byte(block->size);
	size_t aligned_new_size = align_8byte(size);
	if ((uintptr_t)arena + a->offset == (uintptr_t)block->ptr + aligned_size
			&& a->offset + aligned_new_size - aligned_size < a->capacity) {
		a->offset += aligned_new_size;
		a->offset -= aligned_size;
		block->size = size;
		return true;
	}
	if (a->offset + aligned_new_size < a->capacity) {
		void* ptr = (uint8_t*)arena + a->offset;
		memcpy(ptr, block->ptr, block->size > size ? size : block->size);
		block->ptr = ptr;
		block->size = size;
		a->offset += aligned_new_size;
		return true;
	}
	if (a->next) {
		return arena_reallocate(a->next, block, size);
	}
	return false;
}
void arena_deallocate(void* arena, FatPtr block) {
	ArenaAllocator* a = arena;
	size_t aligned_size = align_8byte(block.size);
	if ((uintptr_t)arena + a->offset == (uintptr_t)block.ptr + aligned_size) {
		a->offset -= aligned_size;
		return;
	}
	if (a->next != NULL) { arena_deallocate(a->next, block); }
}
bool arena_owns(void* arena, FatPtr block) {
	ArenaAllocator* a = arena;
	if ((uintptr_t)arena + sizeof(ArenaAllocator) <= (uintptr_t)block.ptr && (uintptr_t)block.ptr < (uintptr_t)arena + a->capacity) {
		return true;
	}
	if (a->next != NULL) {
		return arena_owns(a->next, block);
	}
	return false;
}
void arena_deinit(void* arena) {
	ArenaAllocator* a = arena;
	if (a->next != NULL) {
		arena_deinit(a->next);
	}
	munmap(a, a->capacity);
}
#ifdef TRIBULIB_DEBUG
void _arena_dump(void* arena, int indent) {
	ArenaAllocator* a = arena;
	INDENT(indent);
	printf("arena: [ capacity = %u, offset = %u ]\n", a->capacity, a->offset);
	if (a->next != NULL) {
		_arena_dump(a->next, indent + 1);
	}
}
#endif // TRIBULIB_DEBUG
IAllocator arena_allocator(ArenaAllocator* arena) {
	ArenaAllocator* a = arena;
	if (arena == NULL) {
		a = arena_init(ARENA_BASE_SIZE);
	} else if (!arena->capacity) {
		a = arena_init(ARENA_BASE_SIZE);
		memcpy(arena, a, sizeof(ArenaAllocator));
	}
	return (IAllocator) {
		.ptr = a,
		.vtab = {
			.allocate = arena_allocate,
			.reallocate = arena_reallocate,
			.deallocate = arena_deallocate,
			.owns = arena_owns,
			.deinit = arena_deinit,
#ifdef TRIBULIB_DEBUG
			.dump = _arena_dump,
#endif // TRIBULIB_DEBUG
		},
	};
}

LinearMarker arena_set_marker(void* arena) {
	ArenaAllocator* a = arena;

	int depth = 0;
	while (a->next != NULL && a->next->offset > sizeof(*a)) {
		a = a->next;
		++depth;
	}

	return (LinearMarker){
		.offset = a->offset,
		.depth = depth,
	};
}
void arena_reset_marker(void* arena, LinearMarker marker) {
	ArenaAllocator* a = arena;
	for (uint32_t i = 0; i < marker.depth; ++i) {
		assert(a->next && "should be unable to happen if proper marker is passed");
		a = a->next;
	}

	a->offset = marker.offset;

	if (a->next != NULL) {
		arena_clear(a->next);
	}
}
void arena_clear(void* arena) {
	ArenaAllocator* a = arena;
	a->offset = sizeof(*a);
	while (a->next != NULL) {
		a = a->next;
		a->offset = sizeof(*a);
	}
}
ILinearAllocator arena_linear_allocator(ArenaAllocator* arena) {
	return (ILinearAllocator) { 
		.base = arena_allocator(arena),
		.vtab = {
			.set_marker = arena_set_marker,
			.reset_marker = arena_reset_marker,
			.clear = arena_clear,
		},
	};
}

/*
 * free list allocator
 */

FreeListAllocator* free_list_init(IAllocator base, uint32_t min, uint32_t max) {
	if (max < 8 || min >= max) {
		return NULL;
	}
	FatPtr block = a_allocate(&base, sizeof(FreeListAllocator));
	if (block_is_null(block)) {
		return NULL;
	}

	FreeListAllocator* free_list = block.ptr;
	free_list->base = base;
	free_list->min = min;
	free_list->max = max;
	free_list->free_list = NULL;

	return free_list;
}
FatPtr free_list_allocate(void* free_list, size_t size) {
	FreeListAllocator* f = free_list;
	if (size < f->min || f->max < size) {
		return null_block();
	}
	if (f->free_list != NULL) {
		void** ptr = f->free_list;
		f->free_list = *ptr;
		return (FatPtr) {
			.ptr = ptr,
			.size = size,
		};
	}
	return a_allocate(&f->base, size);
}
bool free_list_reallocate(void* free_list, FatPtr* block, size_t size) {
	FreeListAllocator* f = free_list;
	if (!a_owns(&f->base, *block)) {
		return false;
	}
	if (size < f->min || f->max < size) {
		return false;
	}
	block->size = size;
	return true;
}
void free_list_deallocate(void* free_list, FatPtr block) {
	if (!free_list_owns(free_list, block)) { return; }

	FreeListAllocator* f = free_list;
	void** ptr = block.ptr;
	*ptr = f->free_list;
	f->free_list = ptr;
}
bool free_list_owns(void* free_list, FatPtr block) {
	FreeListAllocator* f = free_list;
	return a_owns(&f->base, block);
}
void free_list_deinit(void* free_list) {
	FreeListAllocator* f = free_list;
	if (f->base.vtab.deinit != NULL) {
		a_deinit(&f->base);
	}
}
#ifdef TRIBULIB_DEBUG
void _free_list_dump(void* free_list, int indent) {
	FreeListAllocator* f = free_list;
	INDENT(indent);
	printf("free list: [ min = %u, max = %u, count = ", f->min, f->max);
	void** next = f->free_list;
	int count = 0;
	while (next) {
		++count;
		next = *next;
	}
	printf("%d ]\n", count);
	a_dump(&f->base, indent + 1);
}
#endif // TRIBULIB_DEBUG
IAllocator free_list_allocator(FreeListAllocator* free_list) {
	return (IAllocator) {
		.ptr = (free_list ? free_list : free_list_init(arena_allocator(NULL), 17, 32)),
		.vtab = {
			.allocate = free_list_allocate,
			.reallocate = free_list_reallocate,
			.deallocate = free_list_deallocate,
			.owns = free_list_owns,
			.deinit = free_list_deinit,
#ifdef TRIBULIB_DEBUG
			.dump = _free_list_dump,
#endif // TRIBULIB_DEBUG
		},
	};
}

/*
 * fallback allocator
 */

FallbackAllocator* fallback_init(IAllocator alloc1, IAllocator alloc2) {
	FallbackAllocator* f = NULL;

	FatPtr block = a_allocate(&alloc1, sizeof(FallbackAllocator));
	if (block_is_null(block)) {
		block = a_allocate(&alloc2, sizeof(FallbackAllocator));
	}

	f = block.ptr;
	f->allocator1 = alloc1;
	f->allocator2 = alloc2;

	return f;
}
FatPtr fallback_allocate(void* fallback, size_t size) {
	FallbackAllocator* f = fallback;
	FatPtr block = a_allocate(&f->allocator1, size);
	if (!block_is_null(block)) { return block; }
	return a_allocate(&f->allocator2, size);
}
bool fallback_reallocate(void* fallback, FatPtr* block, size_t size) {
	FallbackAllocator* f = fallback;
	if (a_owns(&f->allocator1, *block)) {
		return a_reallocate(&f->allocator1, block, size);
	} else if (a_owns(&f->allocator2, *block)) {
		return a_reallocate(&f->allocator2, block, size);
	}
	return false;
}
void fallback_deallocate(void* fallback, FatPtr block) {
	FallbackAllocator* f = fallback;
	if (a_owns(&f->allocator1, block)) {
		a_deallocate(&f->allocator1, block);
	} else if (a_owns(&f->allocator2, block)) {
		a_deallocate(&f->allocator2, block);
	}
}
bool fallback_owns(void* fallback, FatPtr block) {
	FallbackAllocator* f = fallback;
	return a_owns(&f->allocator1, block) || a_owns(&f->allocator2, block);
}
void fallback_deinit(void* fallback) {
	FallbackAllocator* f = fallback;
	FatPtr block = {
		.ptr = f,
		.size = sizeof(FallbackAllocator),
	};
	if (a_owns(&f->allocator1, block)) {
		if (f->allocator2.vtab.deinit) { a_deinit(&f->allocator2); }
		if (f->allocator1.vtab.deinit) { a_deinit(&f->allocator1); }
	} else if (a_owns(&f->allocator2, block)) {
		if (f->allocator1.vtab.deinit) { a_deinit(&f->allocator1); }
		if (f->allocator2.vtab.deinit) { a_deinit(&f->allocator2); }
	}
}
#ifdef TRIBULIB_DEBUG
void _fallback_dump(void* fallback, int indent) {
	FallbackAllocator* f = fallback;
	INDENT(indent);
	printf("fallback:\n");
	a_dump(&f->allocator1, indent + 1);
	a_dump(&f->allocator2, indent + 1);
}
#endif // TRIBULIB_DEBUG
IAllocator fallback_allocator(FallbackAllocator* fallback) {
	assert(fallback);
	return (IAllocator) {
		.ptr = fallback,
		.vtab = {
			.allocate = fallback_allocate,
			.reallocate = fallback_reallocate,
			.deallocate = fallback_deallocate,
			.owns = fallback_owns,
			.deinit = fallback_deinit,
#ifdef TRIBULIB_DEBUG
			.dump = _fallback_dump,
#endif // TRIBULIB_DEBUG
		},
	};
}

/*
 * segregated allocator,
 */

SegregatedAllocator* segregated_init(IAllocator alloc1, IAllocator alloc2, size_t limit) {
	SegregatedAllocator* segregated = NULL;
	if (sizeof(SegregatedAllocator) <= limit) {
		FatPtr block = a_allocate(&alloc1, sizeof(SegregatedAllocator));
		if (block_is_null(block)) { goto end; }
		goto done;
	}
	FatPtr block = a_allocate(&alloc2, sizeof(SegregatedAllocator));
	if (block_is_null(block)) { goto end; }

done:
	segregated = block.ptr;

	segregated->allocator1 = alloc1;
	segregated->allocator2 = alloc2;
	segregated->limit = limit;
end:
	assert(segregated);
	return segregated;
}
FatPtr segregated_allocate(void* segregated, size_t size) {
	SegregatedAllocator* s = segregated;
	if (size <= s->limit) {
		return a_allocate(&s->allocator1, size);
	}
	return a_allocate(&s->allocator2, size);
}
bool segregated_reallocate(void* segregated, FatPtr* block, size_t size) {
	SegregatedAllocator* s = segregated;
	if (block->size <= s->limit && size <= s->limit) {
		return a_reallocate(&s->allocator1, block, size);
	} else if (block->size > s->limit && size > s->limit) {
		return a_reallocate(&s->allocator2, block, size);
	} else if (block->size <= s->limit && size > s->limit) {
		FatPtr new_block = a_allocate(&s->allocator2, size);
		if (block_is_null(new_block)) { return false; }

		memcpy(new_block.ptr, block->ptr, block->size);
		a_deallocate(&s->allocator1, *block);
		memcpy(block, &new_block, sizeof(*block));

		return true;
	} else if (block->size > s->limit && size <= s->limit) {
		FatPtr new_block = a_allocate(&s->allocator1, size);
		if (block_is_null(new_block)) { return false; }

		memcpy(new_block.ptr, block->ptr, size);
		a_deallocate(&s->allocator2, *block);
		memcpy(block, &new_block, sizeof(*block));

		return true;
	} else {
		assert(0 && "unreachable");
	}
}
void segregated_deallocate(void* segregated, FatPtr block) {
	SegregatedAllocator* s = segregated;
	if (block.size <= s->limit) {
		a_deallocate(&s->allocator1, block);
		return;
	}
	a_deallocate(&s->allocator2, block);
}
bool segregated_owns(void* segregated, FatPtr block) {
	SegregatedAllocator* s = segregated;
	if (block.size <= s->limit) {
		return a_owns(&s->allocator1, block);
	}
	return a_owns(&s->allocator2, block);
}
void segregated_deinit(void* segregated) {
	SegregatedAllocator* s = segregated;
	if (sizeof(SegregatedAllocator) <= s->limit) {
		a_deinit(&s->allocator2);
		a_deinit(&s->allocator1);
		return;
	}
	a_deinit(&s->allocator1);
	a_deinit(&s->allocator2);
}
#ifdef TRIBULIB_DEBUG
void _segregated_dump(void* segregated, int indent) {
	SegregatedAllocator* s = segregated;
	INDENT(indent);
	printf("segregated: [ limit = %zu ]\n", s->limit);
	a_dump(&s->allocator1, indent + 1);
	a_dump(&s->allocator2, indent + 1);
}
#endif // TRIBULIB_DEBUG
IAllocator segregated_allocator(SegregatedAllocator* segregated) {
	return (IAllocator) {
		.ptr = segregated,
		.vtab = {
			.allocate = segregated_allocate,
			.reallocate = segregated_reallocate,
			.deallocate = segregated_deallocate,
			.owns = segregated_owns,
			.deinit = segregated_deinit,
#ifdef TRIBULIB_DEBUG
			.dump = _segregated_dump,
#endif // TRIBULIB_DEBUG
		},
	};
}

/*
 * basic heap allocator
 */

struct _HeapChunk {
	uint64_t size : 63;
	uint8_t is_free : 1;
};

static_assert(sizeof(struct _HeapChunk) == 8, "struct _HeapChunk must be 8 bytes wide");

HeapAllocator* _heap_init(size_t size) {
	size_t aligned_size = align_8byte(size);
	HeapAllocator* heap = mmap(NULL, aligned_size, PROT_READ | PROT_WRITE, MAP_ANONYMOUS | MAP_PRIVATE, -1, 0);

	heap->capacity = aligned_size;
	heap->next = NULL;

	struct _HeapChunk* chunk = (void*)(heap + 1);
	chunk->size = aligned_size - sizeof(*heap) - sizeof(*chunk);
	chunk->is_free = 1;

	return heap;
}
HeapAllocator* heap_init(void) {
	return _heap_init(HEAP_BASE_SIZE);
}
FatPtr heap_allocate(void* heap, size_t size) {
	HeapAllocator* h = heap;	
	
	struct _HeapChunk* chunk = (void*)(h + 1);
	size_t aligned_size = align_8byte(size);
	while (!chunk->is_free || aligned_size > chunk->size) {
		chunk = (void*)((uint8_t*)(chunk + 1) + chunk->size);
		if ((uintptr_t)chunk >= (uintptr_t)((uint8_t*)heap + h->capacity)) {
			size_t cap = h->capacity;
			while ((cap <<= 1) < size + sizeof(HeapAllocator) + sizeof(struct _HeapChunk));

			if (h->next == NULL) {
				h->next = _heap_init(cap);
			}
			return heap_allocate(h->next, size);
		}
	}

	size_t saved_size = chunk->size;
	chunk->size = aligned_size;
	chunk->is_free = false;

	void* ptr = chunk + 1;

	chunk = (void*)((uint8_t*)ptr + aligned_size);
	if (saved_size != aligned_size || (uintptr_t)chunk >= (uintptr_t)heap + h->capacity) {
		chunk->size = saved_size - sizeof(struct _HeapChunk) - aligned_size;
		chunk->is_free = true;
	}

	return (FatPtr) {
		.ptr = ptr,
		.size = size,
	};
}
bool heap_reallocate(void* heap, FatPtr* block, size_t size) {
	if (!heap_owns(heap, *block)) { return false; }

	if (align_8byte(size) == align_8byte(block->size)) {
		block->size = size;
		return true;
	}

	struct _HeapChunk* chunk = (struct _HeapChunk*)block->ptr - 1;
	if (size < block->size) {
		size_t dif = chunk->size - align_8byte(size) - sizeof(struct _HeapChunk);
		block->size = size;
		chunk->size = align_8byte(size);

		chunk = (struct _HeapChunk*)((uint8_t*)block->ptr + chunk->size);
		chunk->size = dif;
		chunk->is_free = true;
		return true;
	}

	heap_deallocate(heap, *block);
	FatPtr new_block = heap_allocate(heap, size);
	if (block_is_null(new_block)) {
		return false;
	}

	memcpy(new_block.ptr, block->ptr, block->size);
	memcpy(block, &new_block, sizeof(FatPtr));

	return true;
}
void _heap_compress(HeapAllocator* heap) {
	struct _HeapChunk* chunk = (void*)(heap + 1);
	for (;;) {
		struct _HeapChunk* next = (void*)((uint8_t*)(chunk + 1) + chunk->size);

		if ((uintptr_t)next >= (uintptr_t)heap + heap->capacity) { break; }
		
		if (chunk->is_free && next->is_free) {
			chunk->size += sizeof(struct _HeapChunk) + next->size;
		} else {
			chunk = next;
		}
	}

	if (heap->next != NULL) {
		_heap_compress(heap->next);
	}
}
void heap_deallocate(void* heap, FatPtr block) {
	HeapAllocator* h = heap;
	if (!heap_owns(heap, block)) { return; }

	struct _HeapChunk* chunk = (struct _HeapChunk*)block.ptr - 1;
	size_t aligned_size = align_8byte(block.size);
	assert(chunk->size == aligned_size && "trying to free a block in a heap but it's not the same size");
	chunk->is_free = 1;

	struct _HeapChunk* chunk_next = (void*)((uint8_t*)(chunk + 1) + chunk->size);
	if (chunk_next->is_free && (uintptr_t)chunk_next < (uintptr_t)heap + h->capacity) {
		chunk->size += chunk_next->size + sizeof(struct _HeapChunk);
	}

	if (h->counter++ == 15) {
		_heap_compress(heap);
		h->counter = 0;
	}
}
bool heap_owns(void* heap, FatPtr block) {
	HeapAllocator* h = heap;
	if ((uintptr_t)(h + 1) <= (uintptr_t)block.ptr && (uintptr_t)block.ptr < (uintptr_t)((uint8_t*)heap + h->capacity)) {
		return true;
	}
	if (h->next) {
		return heap_owns(h->next, block);
	}
	return false;
}
void heap_deinit(void* heap) {
	HeapAllocator* h = heap;
	if (h->next != NULL) {
		heap_deinit(h->next);
	}
	munmap(h, h->capacity);
}
#ifdef TRIBULIB_DEBUG
void _heap_dump(void* heap, int indent) {
	HeapAllocator* h = heap;
	INDENT(indent);
	printf("heap: [ capacity = %zu, counter = %d ],\n", (size_t)h->capacity, (int)h->counter);
	INDENT(indent);
	struct _HeapChunk* chunk = (void*)(h + 1);
	for (int i = 0;; ++i) {
		printf("(%d: %6zu), ", (int)chunk->is_free, (size_t)chunk->size);
		chunk = (void*)((uint8_t*)(chunk + 1) + chunk->size);
		if ((uintptr_t)chunk >= (uintptr_t)heap + h->capacity) { break; }
		if (i == 4) {
			putchar('\n');
			INDENT(indent);
			i = 0;
		}
	}
	putchar('\n');

	if (h->next != NULL) {
		_heap_dump(h->next, indent + 1);
	}
}
#endif // TRIBULIB_DEBUG
IAllocator heap_allocator(void) {
	return (IAllocator) {
		.ptr = NULL,
		.vtab = {
			.allocate = heap_allocate,
			.reallocate = heap_reallocate,
			.deallocate = heap_deallocate,
			.owns = heap_owns,
			.deinit = heap_deinit,
#ifdef TRIBULIB_DEBUG
			.dump = heap_dump,
#endif // TRIBULIB_DEBUG
		},
	};
}

/*
 * libc allocator
 */

FatPtr glibc_allocate(void* _, size_t size) {
	(void)_;
	void* ptr = malloc(size);
	if (ptr == NULL) { return null_block(); }

	return (FatPtr) { 
		.ptr = ptr,
		.size = size,
	};
}
bool glibc_reallocate(void* _, FatPtr* block, size_t size) {
	(void)_;
	block->ptr = realloc(block->ptr, size);

	if (block->ptr == NULL) {
		block->size = 0;
		return false;
	}

	block->size = size;
	return true;
}
void glibc_deallocate(void* _, FatPtr block) {
	(void)_;
	free(block.ptr);
}
IAllocator glibc_allocator(void) {
	return (IAllocator) {
		.ptr = NULL,
		.vtab = {
			.allocate = glibc_allocate,
			.reallocate = glibc_reallocate,
			.deallocate = glibc_deallocate,
			.owns = NULL,
			.deinit = NULL,
		},
	};
}

/*
 * custom heap (glibc like) allocator
 */

static IAllocator _main_heap = { 0 };
static StackAllocator _stack_heap[16384];
IAllocator main_allocator(void) {
	if (_main_heap.ptr) { goto end; }

	stack_init(_stack_heap);

	int i = 10;
	IAllocator bucket = segregated_allocator(segregated_init(
				free_list_allocator(free_list_init(arena_allocator(NULL), 1, 1 << i)),
				heap_allocator(),
				1 << i));

	for (--i; (1 << i) >= 8; --i) {
		bucket = segregated_allocator(segregated_init(
					free_list_allocator(free_list_init(arena_allocator(NULL), 1, 1 << i)),
					bucket,
					1 << i));
	}
	
	_main_heap = fallback_allocator(fallback_init(stack_allocator(_stack_heap), bucket));
end:
	return _main_heap;
}

#endif // TRIBULIB_IMPLEMENTATION

#endif // _TRIBULIB_H_
