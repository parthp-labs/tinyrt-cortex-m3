#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "heap.h"

#define BLOCK_METADATA_SIZE sizeof(struct HeapBlock)

extern uint32_t _heap_start;
extern uint32_t _heap_size;

struct HeapBlock* heap_start;

int heap_init() {
    uint32_t total_size = (uint32_t)&_heap_size;

    if (total_size <= sizeof(struct HeapBlock)) {
        return -1; // Heap region too small for even one block header
    }

    heap_start = (struct HeapBlock*)&_heap_start;
    heap_start->size = total_size;
    heap_start->available = true;
    heap_start->next = NULL;

    return 0;
}

void* heap_allocate(int32_t payload_size) {
    struct HeapBlock* temp = heap_start;

    // Reaching the block which has available memory
    uint32_t required_size = payload_size + BLOCK_METADATA_SIZE;
    while (temp->size <= required_size || temp->available == false) {
        temp = temp->next;
    }

    uint32_t new_size = BLOCK_METADATA_SIZE + payload_size;
    
    // Creating new block
    struct HeapBlock* new_block = (struct HeapBlock*)((uint8_t*)temp + new_size);
    new_block->size = (uint32_t)&_heap_size - new_size;
    new_block->available = true;
    new_block->next = NULL;

    temp->size = new_size;
    temp->available = false;
    temp->next = new_block;

    return (void *)((uint8_t *)temp + BLOCK_METADATA_SIZE);
}