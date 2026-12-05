#define TRIBULIB_IMPLEMENTATION
#define CYLIBX_IMPLEMENTATION
#include "cylibx.h"

typedef struct {
	int key;
	int value;
} kv_t; 

int main(void) {
	kv_t* kvs = NULL;
	hm_put(&kvs, (int){ 1 }, (int){ 0 });
	hm_put(&kvs, (int){ 2 }, (int){ 1 });
	hm_put(&kvs, (int){ 3 }, (int){ 1 });
	hm_put(&kvs, (int){ 4 }, (int){ 2 });
	hm_put(&kvs, (int){ 5 }, (int){ 3 });
	hm_put(&kvs, (int){ 6 }, (int){ 5 });
	hm_put(&kvs, (int){ 7 }, (int){ 8 });
	hm_put(&kvs, (int){ 8 }, (int){ 13 });
	hm_put(&kvs, (int){ 7 }, (int){ 21 });
	kv_t out = { 0 };
	IIter iter = hm_iterator(kvs);
	while (iter_next(&iter, &out)) {
		printf("%d -> %d\n", out.key, out.value);
	}
	printf("%d\n", hm_len(kvs));

	printf("at: %d\n", *hm_get(kvs, (int){ 7 }));
	return 0;
}
