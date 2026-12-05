#define TRIBULIB_DEBUG
#define TRIBULIB_IMPLEMENTATION
#include "../../tribulib.h"

int main(void) {
	allocator_t arena = arena_allocator(arena_init(8192));

	block_t b = a_allocate(&arena, 50);
	assert(!block_is_null(b) && b.size == 50);
	a_dump(&arena, 0);

	a_deinit(&arena);
	return 0;
}
