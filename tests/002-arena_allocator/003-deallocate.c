#define TRIBULIB_DEBUG
#define TRIBULIB_IMPLEMENTATION
#include "../../tribulib.h"

int main(void) {
	allocator_t arena = arena_allocator(arena_init(8192));

	block_t b1 = a_allocate(&arena, 16);
	assert(!block_is_null(b1));
	a_deallocate(&arena, b1);
	a_dump(&arena, 0);

	block_t b2 = a_allocate(&arena, 16);
	assert(!block_is_null(b2));
	a_allocate(&arena, 16);
	a_deallocate(&arena, b2);
	a_dump(&arena, 0);

	a_deinit(&arena);
	return 0;
}
