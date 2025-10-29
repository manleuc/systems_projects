#include "mmu.h"
#include "pagesim.h"
#include "va_splitting.h"
#include "swapops.h"
#include "stats.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

/* The frame table pointer. You will set this up in system_init. */
fte_t *frame_table;

/**
 * --------------------------------- PROBLEM 2 --------------------------------------
 * Checkout PDF sections 4 for this problem
 *
 * In this problem, you will initialize the frame_table pointer. The frame table will
 * be located at physical address 0 in our simulated memory. You should zero out the
 * entries in the frame table, in case for any reason physical memory is not clean.
 *
 * HINTS:
 *      - mem: Simulated physical memory already allocated for you.
 *      - PAGE_SIZE: The size of one page
 * ----------------------------------------------------------------------------------
 */
void system_init(void)
{
    memset(mem, 0, PAGE_SIZE); // initializes memory into mem starting at 0 the size of page
    frame_table = (fte_t *)mem; //frame_table ptr is now in physical frame 0
    (*frame_table).protected = 1; 
}

/**
 * --------------------------------- PROBLEM 5 --------------------------------------
 * Checkout PDF section 6 for this problem
 *
 * Takes an input virtual address and performs a memory operation.
 *
 * @param addr virtual address to be translated
 * @param access 'r' if the access is a read, 'w' if a write
 * @param data If the access is a write, one byte of data to written to our memory.
 *             Otherwise NULL for read accesses.
 *
 * HINTS:
 *      - Remember that not all the entry in the process's page table are mapped in.
 *      Check what in the pte_t struct signals that the entry is mapped in memory.
 * ----------------------------------------------------------------------------------
 */
uint8_t mem_access(vaddr_t addr, char access, uint8_t data)
{
    pte_t *temp = (pte_t*) (mem + PTBR * PAGE_SIZE) + vaddr_vpn(addr); //temp index page table entry equal to start of mem + remember ptbr stores starting address of each processes page table
    if(!(*temp).valid) {
        page_fault(addr); // if page at this index is invalid -> page_fault
    }
    (*temp).referenced = 1;// set frame table as referenced
    paddr_t physical_address = (paddr_t)(((*temp).pfn << OFFSET_LEN)) | vaddr_offset(addr);
    stats.accesses++;

    // r read access
    if (access == 'r')
    {
        return mem[physical_address];
    }
    else // w write access
    {
        (*temp).dirty = 1;
        mem[physical_address] = data;
        return mem[physical_address];
    }
    
    //./vm-sim -i traces/mcf.trace -rlru > output.txt
//This command will print your output into a txt file

//diff output.txt outputs/mcf_lru.log > diff.txt
}