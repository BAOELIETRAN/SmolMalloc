#define HEAP_SIZE 1000
#define MIN_USABLE_MEMORY 10

struct block_header{
    // block size --> size of the whole memory chunk, not just usable memory.
    // easier to free
    size_t block_size;
    bool is_free;
};

struct block_footer{
    size_t block_size;
};

struct free_block{
    // address --> usable address
    void* block_address;
    // block size --> usable amount of memory in a block
    size_t block_size;
    free_block* prev;
    free_block* next;
};

free_block* free_block_header = nullptr;

void* allocate_new_heap();
free_block* merge_free_memory_blocks(block_header*, block_header*, char*, char*, free_block*, free_block*);
void coalesce_free_memory_blocks(free_block*);
free_block* add_to_free_list(void*, size_t);
void pop_from_free_list(free_block*);
void* allocate_memory(size_t);
void free_allocated_memory(void*);

