#define TRIBULIB_IMPLEMENTATION
#include "../../tribulib.h"

int main(void) {
	allocator_t allocator = null_allocator();
	block_t block = { .ptr = NULL, .size = 0 };
	a_deallocate(&allocator, block);
	return 0;
}
