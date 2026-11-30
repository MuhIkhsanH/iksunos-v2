#include "iksun.h"

#define MEM_INFO_ADDR   0x0500
#define HEAP_START_ADDR 0x100000

typedef struct BlockHeader {
    unsigned int size;
    int is_free;
    struct BlockHeader* next;
} BlockHeader;

static BlockHeader* heap_head = 0;
static unsigned int total_ram_kb = 0;
static unsigned int heap_max_bytes = 0;

void mem_init() {
    total_ram_kb = *(unsigned int*)MEM_INFO_ADDR;
    if (total_ram_kb < 2048) {
        total_ram_kb = 16384;
    }

    unsigned int total_bytes = total_ram_kb * 1024;
    heap_max_bytes = total_bytes - HEAP_START_ADDR;

    heap_head = (BlockHeader*)HEAP_START_ADDR;
    heap_head->size = heap_max_bytes - sizeof(BlockHeader);
    heap_head->is_free = 1;
    heap_head->next = 0;
}

void* kmalloc(unsigned int size) {
    if (!heap_head) mem_init();
    if (size == 0) return 0;

    size = (size + 3) & ~3;

    BlockHeader* curr = heap_head;
    while (curr) {
        if (curr->is_free && curr->size >= size) {
            if (curr->size >= size + sizeof(BlockHeader) + 16) {
                BlockHeader* new_block = (BlockHeader*)((unsigned char*)curr + sizeof(BlockHeader) + size);
                new_block->size = curr->size - size - sizeof(BlockHeader);
                new_block->is_free = 1;
                new_block->next = curr->next;

                curr->size = size;
                curr->next = new_block;
            }
            curr->is_free = 0;
            return (void*)((unsigned char*)curr + sizeof(BlockHeader));
        }
        curr = curr->next;
    }
    return 0;
}

void kfree(void* ptr) {
    if (!ptr) return;

    BlockHeader* block = (BlockHeader*)((unsigned char*)ptr - sizeof(BlockHeader));
    block->is_free = 1;

    BlockHeader* curr = heap_head;
    while (curr && curr->next) {
        if (curr->is_free && curr->next->is_free) {
            curr->size += sizeof(BlockHeader) + curr->next->size;
            curr->next = curr->next->next;
        } else {
            curr = curr->next;
        }
    }
}

unsigned int mem_get_total_kb() {
    if (!heap_head) mem_init();
    return total_ram_kb;
}

unsigned int mem_get_used_kb() {
    if (!heap_head) mem_init();
    unsigned int used_bytes = 1024 * 1024;
    BlockHeader* curr = heap_head;
    while (curr) {
        if (!curr->is_free) {
            used_bytes += curr->size + sizeof(BlockHeader);
        }
        curr = curr->next;
    }
    return used_bytes / 1024;
}

unsigned int mem_get_free_kb() {
    unsigned int total = mem_get_total_kb();
    unsigned int used = mem_get_used_kb();
    return (total > used) ? (total - used) : 0;
}