#define TRIBULIB_IMPLEMENTATION
#define CYLIBX_IMPLEMENTATION
#define OBIECTLIB_IMPLEMENTATION
#include <obiectlib.h>

int main(void) {
	StrBuilder sb = { 0 };
	sb_append_file(&sb, STDIN_FILENO);
	String str = sb_to_str(&sb, NULL);

	JSON json = json_from_str(NULL, &str);

	String parsed = json_to_str(&json, NULL);
	printf("%.*s\n", STR_SPREAD(&parsed));
	
	json_deinit(&json, NULL);
	return 0;
}
