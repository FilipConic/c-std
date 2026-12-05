#define TRIBULIB_IMPLEMENTATION
#define TRIBULIB_DEBUG
#include "../../tribulib.h"

int main(void) {
	allocator_t fl = free_list_allocator(free_list_init(arena_allocator(arena_init(8192)), 16, 32));

	block_t block = a_allocate(&fl, 16);
	assert(!block_is_null(block));

	assert(a_reallocate(&fl, &block, 32));
	assert(block.size == 32);

	assert(a_reallocate(&fl, &block, 24));
	assert(block.size == 24);

	assert(!a_reallocate(&fl, &block, 40));

	a_deinit(&fl);
	return 0;
}
