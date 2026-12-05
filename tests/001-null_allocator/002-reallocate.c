#define TRIBULIB_IMPLEMENTATION
#include "../../tribulib.h"

int main(void) {
	allocator_t allocator = null_allocator();
	block_t block = a_allocate(&allocator, 0);
	if (!a_reallocate(&allocator, &block, 1)) { return 1; }
	printf("ptr = %p, size = %zu\n", block.ptr, block.size);
	return 0;
}
