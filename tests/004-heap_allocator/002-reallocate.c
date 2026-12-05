#define TRIBULIB_IMPLEMENTATION
#define TRIBULIB_DEBUG
#include "../../tribulib.h"

int main(void) {
	allocator_t heap = heap_allocator();

	block_t block = a_allocate(&heap, 120);
	assert(!block_is_null(block));
	a_dump(&heap, 0);

	assert(a_reallocate(&heap, &block, 240));
	assert(block.size == 240);
	a_dump(&heap, 0);

	block_t block2 = a_allocate(&heap, 64);
	assert(!block_is_null(block2));
	block_t block3 = a_allocate(&heap, 64);
	assert(!block_is_null(block3));
	a_deallocate(&heap, block2);
	a_dump(&heap, 0);

	assert(a_reallocate(&heap, &block, 240 + 72));
	assert(block.size == 240 + 72);
	a_dump(&heap, 0);

	assert(a_reallocate(&heap, &block, 240 + 70));
	assert(block.size == 240 + 70);
	a_dump(&heap, 0);

	assert(a_reallocate(&heap, &block, 500));
	assert(block.size == 500);
	a_dump(&heap, 0);

	block_t block4 = a_allocate(&heap, 64608);
	assert(!block_is_null(block4));
	a_dump(&heap, 0);

	assert(a_reallocate(&heap, &block, 600));
	assert(block.size == 600);
	a_dump(&heap, 0);

	a_deinit(&heap);
	return 0;
}
