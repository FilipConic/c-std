#define VOCAR_IMPLEMENTATION
#include <vocar.h>

#define VEXILLA_IMPLEMENTATION
#include <vexilla.h>

typedef struct {
	bool clear;
} Flags;

int main(int argc, char** argv) {
	cmd_rebuild_self(argc, argv, "make", "-I./include/", "-Wall", "-Wextra");

	flag_set_usage("./make [--clear]");
	flag_add_bool(Flags, clear, "used to remove the \"build/\" directory");
	Flags flags;
	flag_parse(&flags, argc, argv);

	if (!flags.clear) {
		Path path = path_from(NULL, ".");
		if (!path_mkdir_p(&path, "build")) {
			return 1;
		}

		CMD cmd = cmd_from(NULL, "gcc", "main.c", "-o", "./build/main", "-I./include/", "-DVEXILLA_IMPLEMENTATION");
		if (cmd_execute(&cmd)) {
			return 1;
		}
		cmd_deinit(&cmd);

		cmd = cmd_from(NULL, "./build/main", "--help");
		cmd_execute(&cmd);
	} else {
		CMD cmd = cmd_from(NULL, "rm", "-r", "./build");
		if (cmd_execute(&cmd)) {
			error_printf("failed to execute --clear");
			return 1;
		}
	}
	return 0;
}
