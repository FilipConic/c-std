#define TRIBULIB_DEBUG
#define TRIBULIB_IMPLEMENTATION
#include "../../tribulib.h"

int main(void) {
	allocator_t arena = arena_allocator(arena_init(8192));

	block_t block = a_allocate(&arena, 64);
	assert(!block_is_null(block));
	assert(a_reallocate(&arena, &block, 128));
	a_dump(&arena, 0);

	a_allocate(&arena, 16);
	assert(a_reallocate(&arena, &block, 192));
	a_dump(&arena, 0);

	a_deinit(&arena);
	return 0;
}
