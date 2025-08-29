#include <iostream>
#include "smolmalloc.hpp"
#include <unistd.h>

/**
 * Gods plan:
 * GOAL: turn this malloc program into library functions that can be called
 * by other programs.
 * GOAL: write malloc functions that can be tested in main() 
 * --> no need to re-run program --> avoid refreshing everything 
 * Step 1: write a function using mmap to ask for heap memory from the OS
 * and format it to become a memory block
 * Step 2: create a free list (doubly linked list) and add that memory to the free list
 * --> for simplicity: for each free block, have a new node to represent it
 * Step 3: write a function to allocate memory from nodes in free list
 * --> need to free old nodes after implementing free()
 * Step 4: write a free() to free allocated memory pointed by a pointer
 * Step 5: Update add_to_free_list() --> coalesce when adding new node to the list
 * Step 6: Fix the segmentation fault & coalesce function (issues: forgot to reassign free_block_header after popping the head node from the free list)
 * Stretch GOAL: update the memory block to have pointers inside.
 */

/*
    allocate_new_heap --> format it into memory block
    return the usable address of the block (does not count header)
*/
void* allocate_new_heap(){
    // request memory from OS
    void* pointer_to_new_block = sbrk(HEAP_SIZE);
    if (pointer_to_new_block == nullptr){
        std::cerr << "Can not allocate new memory from the OS" << std::endl;
        exit(1);
    }
    // format the chunk to become a memory block
    /*
        since the header stands at the beginning of the block.
        we can treat the pointer to this new memory block 
        has a type of block_header.
    */
    block_header* header = reinterpret_cast<block_header*>(pointer_to_new_block);
    header->block_size = HEAP_SIZE;
    header->is_free = true;
    block_footer* footer = reinterpret_cast<block_footer*>(
        (char*)pointer_to_new_block + HEAP_SIZE - sizeof(block_footer)
    );
    footer->block_size = HEAP_SIZE;
    // return (char*)pointer_to_new_block + sizeof(block_header);
    return (char*)pointer_to_new_block + sizeof(block_header);
}

/*
    merge 2 free memory blocks into 1
    and modify the free list
*/
free_block* merge_free_memory_blocks(
    block_header* left_block_header, block_header* right_block_header, char* left_block_header_address, 
    char* right_block_header_address, free_block* node_left, free_block* node_right
){
    // merge 2 free memory blocks into 1
    // update the header of first block and footer of second block
    size_t new_free_block_whole_size = left_block_header->block_size + right_block_header->block_size;
    left_block_header->block_size = new_free_block_whole_size;
    block_footer* new_free_block_footer = reinterpret_cast<block_footer*>(
        left_block_header_address + left_block_header->block_size - sizeof(block_footer)
    );
    new_free_block_footer->block_size = new_free_block_whole_size;
    // from the second block position, free the second block's header and first block's footer
    for (int i = 0; i < sizeof(block_header); i ++){
        *(right_block_header_address + i) = '\0';
    }
    for (int i = 0; i < sizeof(block_footer); i ++){
        *(right_block_header_address - i) = '\0';
    }
    // modify the free list
    // info for the new node
    size_t new_free_block_usable_size = new_free_block_whole_size - sizeof(block_header) - sizeof(block_footer);
    void* new_free_block_usable_address = left_block_header_address + sizeof(block_header);
    std::cout << "New free block usable address: " << new_free_block_usable_address << std::endl;
    // pop and delete two old nodes
    pop_from_free_list(node_left);
    delete node_left;
    pop_from_free_list(node_right);
    delete node_right;
    // create a new node and add it to the free list
    free_block* new_block = add_to_free_list(new_free_block_usable_address, new_free_block_usable_size);
    std::cout << "new_block (merged): " << new_block << std::endl;
    return new_block;
}

/*
    coalesce free memory blocks around new_node if possible
*/
void coalesce_free_memory_blocks(free_block* new_node){
    free_block* prev_node = new_node->prev;
    free_block* next_node = new_node->next;
    if (prev_node != nullptr && next_node != nullptr){
        std::cout << "1" << std::endl;
        // get info about each block
        void* prev_block_usable_address = prev_node->block_address;
        block_header* prev_block_header = reinterpret_cast<block_header*>(prev_block_usable_address - sizeof(block_header));
        size_t prev_block_whole_size = prev_block_header->block_size;
        void* cur_block_usable_address = new_node->block_address;
        block_header* cur_block_header = reinterpret_cast<block_header*>(cur_block_usable_address - sizeof(block_header));
        size_t cur_block_whole_size = cur_block_header->block_size;
        void* next_block_usable_address = next_node->block_address;
        block_header* next_block_header = reinterpret_cast<block_header*>(next_block_usable_address - sizeof(block_header));
        size_t next_block_whole_size = next_block_header->block_size;
        char* prev_block_header_address = reinterpret_cast<char*>(prev_block_header);
        // std::cout << "Prev block header address: " << static_cast<void*>(prev_block_header_address) << std::endl;
        char* cur_block_header_address = reinterpret_cast<char*>(cur_block_header);
        // std::cout << "Cur block header address: " << static_cast<void*>(cur_block_header_address) << std::endl;
        char* next_block_header_address = reinterpret_cast<char*>(next_block_header);
        // compare prev & cur
        if (prev_block_header_address + prev_block_whole_size == cur_block_header_address){
            std::cout << "hola" << std::endl;
            // merge prev & cur
            free_block* philly = merge_free_memory_blocks(prev_block_header, cur_block_header, prev_block_header_address, cur_block_header_address, prev_node, new_node);
            std::cout << "Address: " << philly << std::endl;
            std::cout << "Usable Address: " << philly->block_address << std::endl;
            // currently: philly and next node is disconnected?????
            // while its usable address is smaller than that of next node ?????
            std::cout << "Next address: " << philly->next << std::endl;
            std::cout << "Next address: " << next_node << std::endl;
            std::cout << "Next usable Address: " << next_node->block_address << std::endl;
            std::cout << "Random ass 1: " << next_node->next << std::endl;
            std::cout << "Random ass 2: " << next_node->prev << std::endl;
        }
        // compare cur & next
        if (cur_block_header_address + cur_block_whole_size == next_block_header_address){
            std::cout << "amigos" << std::endl;
            // merge (new)cur & next
            merge_free_memory_blocks(prev_block_header, next_block_header, prev_block_header_address, next_block_header_address, next_node->prev, next_node);
        }
    }
    else if (prev_node == nullptr && next_node != nullptr){
        std::cout << "2" << std::endl;
        void* cur_block_usable_address = new_node->block_address;
        std::cout << "Cur block usable address: " << cur_block_usable_address << std::endl;
        block_header* cur_block_header = reinterpret_cast<block_header*>(cur_block_usable_address - sizeof(block_header));
        std::cout << "Cur block header: " << cur_block_header << std::endl;
        size_t cur_block_whole_size = cur_block_header->block_size;
        std::cout << "Cur block whole size: " << cur_block_whole_size << std::endl;
        void* next_block_usable_address = next_node->block_address;
        std::cout << "Next block usable address: " << next_block_usable_address << std::endl;
        block_header* next_block_header = reinterpret_cast<block_header*>(next_block_usable_address - sizeof(block_header));
        std::cout << "Next block header: " << next_block_header << std::endl;
        size_t next_block_whole_size = next_block_header->block_size;
        std::cout << "Next block whole size: " << next_block_whole_size << std::endl;
        char* cur_block_header_address = reinterpret_cast<char*>(cur_block_header);
        std::cout << "Cur block header address: " << static_cast<void*>(cur_block_header_address) << std::endl;
        char* next_block_header_address = reinterpret_cast<char*>(next_block_header);
        std::cout << "Next block header address: " << static_cast<void*>(next_block_header_address) << std::endl;
        // compare cur & next
        if (cur_block_header_address + cur_block_whole_size == next_block_header_address){
            // merge cur & next
            free_block* philly = merge_free_memory_blocks(cur_block_header, next_block_header, cur_block_header_address, next_block_header_address, new_node, next_node);
            std::cout << "Address: " << philly->block_address << std::endl;
            std::cout << "Next address: " << philly->next << std::endl;
            std::cout << "Next address: " << next_node->block_address << std::endl;
        }
    }
    else if (prev_node != nullptr && next_node == nullptr){
        std::cout << "3" << std::endl;
        void* prev_block_usable_address = prev_node->block_address;
        std::cout << "Prev block usable address: " << prev_block_usable_address << std::endl;
        block_header* prev_block_header = reinterpret_cast<block_header*>(prev_block_usable_address - sizeof(block_header));
        std::cout << "Prev block header: " << prev_block_header << std::endl;
        size_t prev_block_whole_size = prev_block_header->block_size;
        std::cout << "Prev block whole size: " << prev_block_whole_size << std::endl;
        void* cur_block_usable_address = new_node->block_address;
        std::cout << "Cur block usable address: " << cur_block_usable_address << std::endl;
        block_header* cur_block_header = reinterpret_cast<block_header*>(cur_block_usable_address - sizeof(block_header));
        std::cout << "Cur block header: " << cur_block_header << std::endl;
        size_t cur_block_whole_size = cur_block_header->block_size;
        std::cout << "Cur block whole size: " << cur_block_whole_size << std::endl;
        char* prev_block_header_address = reinterpret_cast<char*>(prev_block_header);
        char* cur_block_header_address = reinterpret_cast<char*>(cur_block_header);
        // compare prev & cur
        if (prev_block_header_address + prev_block_whole_size == cur_block_header_address){
            // merge prev & cur
            merge_free_memory_blocks(prev_block_header, cur_block_header, prev_block_header_address, cur_block_header_address, prev_node, new_node);
        }
    }
}

/*
    add the free block to the free list
    order the free blocks by block address
    block_address = start usable address
    block_size = usable block size
*/
free_block* add_to_free_list(void* block_address, size_t block_size){
    // WARNING: need to create a new node in heap, not in stack
    // --> use "new"
    free_block* new_block = new free_block{block_address, block_size, nullptr, nullptr};
    std::cout << "new_block (before): " << new_block << std::endl;
    // add to head
    if (free_block_header == nullptr){
        free_block_header = new_block;
        return new_block;
    }
    // add in the middle
    free_block* temp_block = free_block_header;
    free_block* prev_temp_block = nullptr;
    while (temp_block != nullptr){
        void* cur_block_address = temp_block->block_address;
        if (cur_block_address > block_address){
            if (prev_temp_block != nullptr){
                prev_temp_block->next = new_block;
            }
            new_block->next = temp_block;
            new_block->prev = prev_temp_block;
            temp_block->prev = new_block;
            if (prev_temp_block == nullptr){
                free_block_header = new_block;
            }
            break;
        }
        prev_temp_block = temp_block;
        temp_block = temp_block->next;
    }
    // add at the end
    if (temp_block == nullptr){
        prev_temp_block->next = new_block;
        new_block->prev = prev_temp_block;
    }
    std::cout << "Done adding to the free list" << std::endl;
    std::cout << "new_block (after): " << new_block << std::endl;
    return new_block;
}

/*
    pop the node from the free list
    but not freeing the node
*/
void pop_from_free_list(free_block* node){
    // only 1 node in the list --> pop it
    if (node->prev == nullptr && node->next == nullptr){
        free_block_header = nullptr;
    }
    // pop head
    else if (node->prev == nullptr && node->next != nullptr){
        free_block* next_node = node->next;
        next_node->prev = nullptr;
        // make the node point to null
        node->next = nullptr;
        free_block_header = next_node;
    }
    // pop in the middle
    else if (node->prev != nullptr && node->next != nullptr){
        free_block* prev_node = node->prev;
        free_block* next_node = node->next;
        prev_node->next = next_node;
        next_node->prev = prev_node;
        // make the node point to null
        node->next = nullptr;
        node->prev = nullptr;
    }
    // pop tail
    else if (node->prev != nullptr && node->next == nullptr){
        free_block* prev_node = node->prev;
        prev_node->next = nullptr;
        node->prev = nullptr;
    }
}

/*
    If the requested memory >= heap size --> reject
    going through free list --> first fit
    --> allocate memory.
    If the remaining >= block header + thresh_hold + block_footer
    --> break --> modify the free list.
    If not --> give the whole block.
    If no fit 
    --> return to users said that there is no slot left, need to free something!
    return usable address of the memory block
*/
void* allocate_memory(size_t requested_memory_size){
    size_t splitting_threshold = sizeof(block_footer) + sizeof(block_header) + MIN_USABLE_MEMORY;
    // using first fit for allocation
    free_block* temp = free_block_header;
    while (temp != nullptr){
        if (temp->block_size >= requested_memory_size){
            /*
                if the block can still be splitted
                --> pop the free node represents the free block from the free list
                --> split the free block
                --> return the address of the allocated portion
                --> insert the new free one to the free list
                --> free the node we just popped
            */ 
            if (requested_memory_size <= temp->block_size - splitting_threshold){
                // pop the memory block (node) from the linked list
                pop_from_free_list(temp);
                // split the original block into 2 blocks
                // since the pointer starts at usable memory --> need to step back for the header
                // allocate the first block
                size_t original_block_usable_size = temp->block_size;
                void* original_block_usable_address = temp->block_address;
                block_header* allocated_block_header = reinterpret_cast<block_header*>(original_block_usable_address - sizeof(block_header));
                size_t original_block_size = allocated_block_header->block_size;
                allocated_block_header->block_size = sizeof(block_header) + requested_memory_size + sizeof(block_footer);
                allocated_block_header->is_free = false;
                block_footer* allocated_block_footer = reinterpret_cast<block_footer*>(
                    (char*)original_block_usable_address + requested_memory_size
                );
                allocated_block_footer->block_size = sizeof(block_header) + requested_memory_size + sizeof(block_footer);
                // modify the second block and add it back to the free list
                // access the header of the new block
                void* new_free_block_address = (char*)original_block_usable_address + requested_memory_size + sizeof(block_footer);
                block_header* new_free_block_header = reinterpret_cast<block_header*>(new_free_block_address);
                new_free_block_header->block_size = original_block_size - allocated_block_header->block_size;
                new_free_block_header->is_free = true;
                // access the footer of the new block
                block_footer* new_free_block_footer = reinterpret_cast<block_footer*>(
                    (char*)original_block_usable_address + original_block_usable_size
                );
                new_free_block_footer->block_size = original_block_size - allocated_block_header->block_size;
                // create a new node to present this new free block and add it to the free list
                void* new_free_block_usable_address = (char*)new_free_block_address + sizeof(block_header);
                size_t new_free_block_usable_block_size = original_block_usable_size - requested_memory_size - sizeof(block_footer) - sizeof(block_header);
                add_to_free_list(new_free_block_usable_address, new_free_block_usable_block_size);
                // TODO: free the old node
                delete temp;
                return original_block_usable_address;
            }
            /*
                if the block can not be splitted
                --> pop the node from the free list and free that node
                --> return the address of the whole block
            */
            else{
                pop_from_free_list(temp);
                void* original_block_usable_address = temp->block_address;
                // TODO: free the old node
                delete temp;
                return original_block_usable_address;
            }
        }
        temp = temp->next;
    }
    if (temp == nullptr){
        std::cerr << "The remaining memory is not enough!" << std::endl;
        exit(1);
    }
    return nullptr;
}

/*
    free the allocated memory that is pointed to by pointer
    --> clean the data inside the memory block
    --> set it to be free
    --> add it back to the free list
*/
void free_allocated_memory(void* usable_pointer){
    block_header* target_block_header = reinterpret_cast<block_header*>(usable_pointer - sizeof(block_header));
    size_t target_block_size = target_block_header->block_size;
    size_t target_block_usable_memory_size = target_block_size - sizeof(block_header) - sizeof(block_footer);
    std::cout << "Target block size: " << target_block_size << std::endl;
    std::cout << "Target block usable size: " << target_block_usable_memory_size << std::endl;
    char* cleaner_pointer = reinterpret_cast<char*>(usable_pointer);
    // clean the data
    for (int i = 0; i < target_block_usable_memory_size; i ++){
        *(cleaner_pointer + i) = '\0';
    }
    // set the block to be free
    target_block_header->is_free = true;
    // add the block back to the free list
    free_block* new_block = add_to_free_list(usable_pointer, target_block_usable_memory_size);
    // coalesce when adding new node to the list
    coalesce_free_memory_blocks(new_block);
}

int main(){
    // TODO: after requesting new memory, format it and add to the free list
    void* usable_ptr = allocate_new_heap();
    std::cout << usable_ptr << std::endl;
    block_header* metadata = reinterpret_cast<block_header*>(usable_ptr - sizeof(block_header));
    // print the size of each block
    std::cout << "Whole memory block size: " << metadata->block_size << std::endl;
    std::cout << "Size of the block header: " << sizeof(block_header) << std::endl;
    std::cout << "Size of the block footer: " << sizeof(block_footer) << std::endl;
    std::cout << "Size of the free block: " << sizeof(free_block) << std::endl;
    add_to_free_list(usable_ptr, metadata->block_size - sizeof(block_header) - sizeof(block_footer));
    free_block* temp = free_block_header;
    if (temp != nullptr){
        std::cout << "Address of the free memory block: " << temp->block_address << std::endl;
        std::cout << "Size of the free memory block: " << temp->block_size << std::endl;
    }
    void* first_pointer = allocate_memory(100); 
    std::cout << "Address of the allocated memory block: " << first_pointer << std::endl;
    free_block* first_temp = free_block_header;
    if (first_temp != nullptr){
        std::cout << "Address of the free memory block: " << first_temp->block_address << std::endl;
        std::cout << "Size of the free memory block: " << first_temp->block_size << std::endl;
    }
    std::cout << "---------------------------------------" << std::endl;
    free_allocated_memory(first_pointer);
    first_temp = free_block_header;
    int count_nodes = 0;
    while (first_temp != nullptr){
        std::cout << "Address of the free memory block: " << first_temp->block_address << std::endl;
        std::cout << "Size of the free memory block: " << first_temp->block_size << std::endl;
        count_nodes ++;
        first_temp = first_temp->next;
    }
    std::cout << "Number of nodes: " << count_nodes << std::endl;
    std::cout << "---------------------------------------" << std::endl;
    void* second_pointer = allocate_memory(100); 
    void* third_pointer = allocate_memory(10); 
    std::cout << "Done cutting memory, its time to free them!" << std::endl;
    free_allocated_memory(second_pointer);
    first_temp = free_block_header;
    count_nodes = 0;
    while (first_temp != nullptr){
        std::cout << "Address of the free memory block: " << first_temp->block_address << std::endl;
        std::cout << "Size of the free memory block: " << first_temp->block_size << std::endl;
        count_nodes ++;
        first_temp = first_temp->next;
    }
    std::cout << "Number of nodes: " << count_nodes << std::endl;
    std::cout << "---------------------------------------" << std::endl;
    free_allocated_memory(third_pointer);
    first_temp = free_block_header;
    count_nodes = 0;
    while (first_temp != nullptr){
        std::cout << "Address of the free memory block: " << first_temp->block_address << std::endl;
        std::cout << "Size of the free memory block: " << first_temp->block_size << std::endl;
        count_nodes ++;
        first_temp = first_temp->next;
    }
    std::cout << "Number of node: " << count_nodes << std::endl;
    std::cout << "---------------------------------------" << std::endl;
    void* fourth_pointer = allocate_memory(100); 
    std::cout << "Fourth pointer: " << fourth_pointer << std::endl;
    std::cout << "Done cutting memory, its time to free them!" << std::endl;
    free_allocated_memory(fourth_pointer);
    first_temp = free_block_header;
    count_nodes = 0;
    while (first_temp != nullptr){
        std::cout << "Address of the free memory block: " << first_temp->block_address << std::endl;
        std::cout << "Size of the free memory block: " << first_temp->block_size << std::endl;
        count_nodes ++;
        first_temp = first_temp->next;
    }
    std::cout << "Number of nodes: " << count_nodes << std::endl;
    return 0;
}
