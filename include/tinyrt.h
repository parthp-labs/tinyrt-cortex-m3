#include <stddef.h>
#include <stdbool.h>

int tinyrt_init(void);
bool tinyrt_is_initialized(void);
void *tinyrt_malloc(size_t size);
int tinyrt_free(void *ptr);