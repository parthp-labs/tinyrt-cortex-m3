#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#include "heap.h"
#include "scheduler.h"

// Internal heap block structure
struct HeapBlock
{
    uint32_t size;       // Metadata + payload + padding
    bool available;
    struct HeapBlock *next;
    uint32_t reserved;
};

#define BLOCK_METADATA_SIZE sizeof(struct HeapBlock)

// Linker-provided heap boundaries
extern uint32_t _heap_start;
extern uint32_t _heap_size;

// Internal heap state
static struct HeapBlock *heap_start = NULL;

// Internal heap operation
static struct HeapBlock* heap_coalesce(
    struct HeapBlock *block1,
    struct HeapBlock *block2
);

int heap_init() {
    uint32_t total_size = (uint32_t)&_heap_size;

    if (total_size <= sizeof(struct HeapBlock)) {
        return -1; // Heap region too small for even one block header
    }

    heap_start = (struct HeapBlock*)&_heap_start;
    heap_start->size = total_size;
    heap_start->available = true;
    heap_start->next = NULL;
    heap_start->reserved = 0;

    return 0;
}

struct HeapBlock* heap_coalesce(struct HeapBlock* block1, struct HeapBlock* block2 ) {
    // Checking if blocks are available
    if (block1 == NULL || block2 == NULL 
        || !block1->available || !block2->available 
        || block1->next != block2
        || (uintptr_t)block1 + block1->size != (uintptr_t)block2) {
        return NULL;
    }

    // Creating final block formed after coalescsion
    uint32_t final_size = block1->size + block2->size;

    struct HeapBlock* final_block = block1;
    final_block->size = final_size;
    final_block->available = true;
    final_block->next = block2->next;

    // Zeroing the previously stored
    uintptr_t end = (uintptr_t)final_block + final_size;
    uint32_t *temp = (uint32_t *)((uint8_t *)final_block + BLOCK_METADATA_SIZE);

    while ((uintptr_t)temp < end) {
        *temp = 0;
        temp++;
    }

    return (struct HeapBlock*) final_block;
}

void* heap_allocate(int32_t payload_size) {
    if (payload_size <= 0 || heap_start == NULL) {
        return NULL;
    }
    
    scheduler_lock();
    struct HeapBlock* temp = heap_start;

    if ((uint32_t)payload_size > (UINT32_MAX - BLOCK_METADATA_SIZE - 7u)) {
        scheduler_unlock();
        return NULL;
    }

    // Reaching the block which has available memory
    uint32_t required_size = (BLOCK_METADATA_SIZE + (uint32_t)payload_size + 7u) & ~7u;

    struct HeapBlock* prev = NULL;
    while (temp != NULL && (temp->size < required_size || temp->available == false)) {
        if (prev != NULL && temp->available == true && prev->available == true && prev != temp) {
            temp = heap_coalesce(prev, temp);
        } else {
            prev = temp;
            temp = temp->next;
        }
    }

    if (temp == NULL) {
        scheduler_unlock();
        return NULL;
    }

    uint32_t* payload_addr = (uint32_t*)((uint8_t*)temp + BLOCK_METADATA_SIZE);
  
    // For cases where the temp is the suitable memory block
    if (required_size < temp->size && (temp->size-required_size) >= 24) {   
        // Creating new block
        struct HeapBlock *new_block = (struct HeapBlock *)((uint8_t *)temp + required_size);
        new_block->size = temp->size - required_size;
        new_block->available = true;
        new_block->next = temp->next;
        new_block->reserved = 0;
        
        temp->size = required_size;
        temp->next = new_block;
    }
    temp->available = false;
    temp->reserved = 0;

    scheduler_unlock();
    return (void *)(payload_addr);
}

int heap_free(void *payload) {
    if (payload == NULL || heap_start == NULL) {
        return -1;
    }

    scheduler_lock();
    struct HeapBlock *current = heap_start;
    struct HeapBlock *prev = NULL;

    while (current != NULL) {
        void *expected_payload =
            (uint8_t *)current + BLOCK_METADATA_SIZE;

        if (expected_payload == payload) {
            break;
        }

        prev = current;
        current = current->next;
    }

    if (current == NULL || current->available) {
        scheduler_unlock();
        return -1;
    }

    current->available = true;

    // Merge with next block
    if (current->next != NULL && current->next->available) {
        heap_coalesce(current, current->next);
    }

    // Merge with previous block
    if (prev != NULL && prev->available) {
        heap_coalesce(prev, current);
    }

    scheduler_unlock();
    return 0;
}