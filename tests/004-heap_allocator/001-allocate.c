#define TRIBULIB_IMPLEMENTATION
#define TRIBULIB_DEBUG
#include "../../tribulib.h"

int main(void) {
	allocator_t heap = heap_allocator();

	for (int i = 2; i < 15; ++i) {
		block_t block = a_allocate(&heap, 4 << i);
		assert(!block_is_null(block));
	}
	a_dump(&heap, 0);

	a_deinit(&heap);
	return 0;
}
