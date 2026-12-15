#include <stdint.h>
#include <stdbool.h>

struct HeapBlock
{
    uint32_t size; // size = metadata + payload + padding in
    bool available;
    struct HeapBlock *next;
    uint32_t reserved;
}; // 12 byte header

int heap_init();
struct HeapBlock *heap_coalesce(struct HeapBlock *block1, struct HeapBlock *block2);
void *heap_allocate(int32_t payload_size);
int heap_free(void *block);