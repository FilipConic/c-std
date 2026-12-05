#define TRIBULIB_DEBUG
#define TRIBULIB_IMPLEMENTATION
#include "../../tribulib.h"

int main(void) {
	allocator_t fl = free_list_allocator(free_list_init(arena_allocator(arena_init(8192)), 16, 32));

	block_t blocks[16] = { 0 };
	for (int i = 0; i < 16; ++i) {
		blocks[i] = a_allocate(&fl, 32);
		assert(!block_is_null(blocks[i]));
	}
	a_dump(&fl, 0);

	for (int i = 0; i < 16; ++i) {
		a_deallocate(&fl, blocks[i]);
	}
	a_dump(&fl, 0);

	for (int i = 0; i < 10; ++i) {
		blocks[i] = a_allocate(&fl, 16);
		assert(!block_is_null(blocks[i]));
	}
	a_dump(&fl, 0);

	a_deinit(&fl);
	return 0;
}
