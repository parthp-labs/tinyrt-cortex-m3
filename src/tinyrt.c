#include "tinyrt.h"
#include "kernel.h"

int tinyrt_init(void)
{
    return kernel_init();
}

bool tinyrt_is_initialized(void)
{
    return kernel_is_initialized();
}

void *tinyrt_malloc(size_t size)
{
    return kernel_malloc(size);
}

int tinyrt_free(void *ptr)
{
    return kernel_free(ptr);
}