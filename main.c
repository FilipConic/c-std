#include <vexilla.h>
#include <cylibx.h>

typedef struct _Flag {
	SView value;	
} Flag;

int main(int argc, char** argv) {
	flag_set_usage("./build/main [options..]");
	flag_add_str(Flag, value, "", "String value to pass to this");
	Flag flag;
	flag_parse(&flag, argc, argv);
	
	return 0;
}
