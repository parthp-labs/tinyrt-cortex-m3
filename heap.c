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

struct HeapBlock* heap_coalesce(struct HeapBlock* block1, struct HeapBlock* block2 ) {
    // Checking if blocks are available
    if (block1 == NULL || block2 == NULL 
        || block1->available == false || block2->available == false) {
        return NULL;
    }

    // Creating final block formed after coalescsion
    uint32_t final_size = block1->size + block2->size;
    uint32_t next_block = (uint32_t) block2->next;
    struct HeapBlock* final_block = block1;
    final_block->size = final_size;
    final_block->available = true;
    final_block->next = block2->next;

    // Zeroing the previously stored
    uint32_t* temp = (uint32_t*)((uint8_t*)final_block + BLOCK_METADATA_SIZE);
    while (temp != (uint32_t *)next_block) {
        *temp = 0;
        temp++;
    }

    return (struct HeapBlock*) final_block;
}

void* heap_allocate(int32_t payload_size) {
    struct HeapBlock* temp = heap_start;

    // Reaching the block which has available memory
    uint32_t required_size = payload_size + BLOCK_METADATA_SIZE;
    
    struct HeapBlock* prev = NULL;
    while (temp->size < required_size || temp->available == false) {
        if (temp->available == false) {
            prev = temp;
            temp = temp->next;
            continue;
        }

        // Coalesce previous and current
        if (prev != NULL && prev->available == true && temp->available == true && prev != temp) {
            temp = heap_coalesce(prev, temp);
        } else {
            prev = temp;
            temp = temp->next;
        }
    }

    uint32_t new_size = BLOCK_METADATA_SIZE + payload_size;
    
    // For cases where the temp is the suitable memory block
    if (new_size < temp->size & (temp->size-new_size) >= 20) {
        // Checking if the next block is 8 byte aligned
        uint32_t next_block_addr = (uint32_t)((uint8_t*)temp + new_size);
        uint8_t remainder = (uint8_t)(next_block_addr%8);

        uint32_t* final_pointer = NULL;
        if (remainder != 0) {
            final_pointer = (uint32_t*)((uint8_t*)temp + new_size + remainder);
            new_size += (uint32_t) remainder;
        } else {
            final_pointer = (uint32_t*)((uint8_t*)temp + new_size);
        }

        // Creating new block
        struct HeapBlock* new_block = (struct HeapBlock*)final_pointer;
        new_block->size = temp->size - new_size;
        new_block->available = true;
        new_block->next = temp->next;
        
        temp->size = new_size;
        temp->next = new_block;
        temp->available = false;
    }
    temp->available = false;

    return (void *)((uint8_t *)temp + BLOCK_METADATA_SIZE);
}

int heap_free(void* block) {
    // Block current points to the start of the payload
    block = (uint8_t*)block - BLOCK_METADATA_SIZE; // Move the pointer to the start of the block/node
    ((struct HeapBlock*)block)->available = true;

    // Check if heap coalesce is possible
    if (((struct HeapBlock*)block)->next->available == true) {
        heap_coalesce((struct HeapBlock*)block, ((struct HeapBlock*)block)->next);
    }

    return 0;
}