#include <vexilla.h>
#include <cylibx.h>

typedef struct _Flag {
	SView value;	
	double length;
} Flags;

int main(int argc, char** argv) {
	flag_set_usage("./build/main [options..]");
	flag_add_string(Flags, value, "", "string value to pass to this");
	flag_add_required_double(Flags, length, "amount of time it takes");
	Flags flag;
	flag_parse(&flag, argc, argv);

	printf("length is: %lf\n", flag.length);
	
	return 0;
}
