#define TRIBULIB_DEBUG
#define TRIBULIB_IMPLEMENTATION
#include "../../tribulib.h"

int main(void) {
	allocator_t fl = free_list_allocator(free_list_init(arena_allocator(arena_init(8192)), 8, 16));

	block_t block = a_allocate(&fl, 16);
	assert(block.size == 16);
	
	block_t block2 = a_allocate(&fl, 24);
	assert(block_is_null(block2));

	a_deinit(&fl);
	return 0;
}
