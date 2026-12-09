#define VOCAR_IMPLEMENTATION
#define TRIBULIB_IMPLEMENTATION
#define CYLIBX_IMPLEMENTATION
#include <cylibx.h>
#include <vocar.h>


int main(void) {
	Path path = path_from(NULL, "./tests/");
	path_append(&path, "001-null_allocator/");
	path_debug(&path);
	path_deinit(&path);

	CMD cmd = cmd_from(NULL, "ls");
	printf("%d\n", cmd_execute(&cmd));
	cmd_deinit(&cmd);
	return 0;
}
