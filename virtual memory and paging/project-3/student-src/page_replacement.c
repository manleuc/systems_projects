#include "types.h"
#include "pagesim.h"
#include "mmu.h"
#include "swapops.h"
#include "stats.h"
#include "util.h"

pfn_t select_victim_frame(void);

pfn_t last_evicted = 0;

/**
 * --------------------------------- PROBLEM 7 --------------------------------------
 * Checkout PDF section 7 for this problem
 *
 * Make a free frame for the system to use. You call the select_victim_frame() method
 * to identify an "available" frame in the system (already given). You will need to
 * check to see if this frame is already mapped in, and if it is, you need to evict it.
 *
 * @return victim_pfn: a phycial frame number to a free frame be used by other functions.
 *
 * HINTS:
 *      - When evicting pages, remember what you checked for to trigger page faults
 *      in mem_access
 *      - If the page table entry has been written to before, you will need to use
 *      swap_write() to save the contents to the swap queue.
 * ----------------------------------------------------------------------------------
 */
pfn_t free_frame(void)
{
    pfn_t victim_pfn;
    victim_pfn = select_victim_frame();

    // TODO: evict any mapped pages.
    if (frame_table[victim_pfn].mapped)
    {
        pte_t *temp = (pte_t*)(mem + (* frame_table[victim_pfn].process).saved_ptbr * PAGE_SIZE) + frame_table[victim_pfn].vpn;
        if((*temp).dirty) {
            swap_write(temp, mem + (*temp).pfn * PAGE_SIZE);
            stats.writebacks++;
        }
        frame_table[victim_pfn].mapped = 0;
                        
        (*temp).valid = 0;
    }

    return victim_pfn;
}

/**
 * --------------------------------- PROBLEM 9 --------------------------------------
 * Checkout PDF section 7, 9, and 11 for this problem
 *
 * Finds a free physical frame. If none are available, uses either a
 * randomized, FCFS, or clocksweep algorithm to find a used frame for
 * eviction.
 *
 * @return The physical frame number of a victim frame.
 *
 * HINTS:
 *      - Use the global variables MEM_SIZE and PAGE_SIZE to calculate
 *      the number of entries in the frame table.
 *      - Use the global last_evicted to keep track of the pointer into the frame table
 * ----------------------------------------------------------------------------------
 */
pfn_t select_victim_frame()
{
    /* See if there are any free frames first */
    size_t num_entries = MEM_SIZE / PAGE_SIZE;
    for (size_t i = 0; i < num_entries; i++)
    {
        if (!frame_table[i].protected && !frame_table[i].mapped)
        {
            return i;
        }
    }

    // RANDOM implemented for you.
    if (replacement == RANDOM)
    {
        /* Play Russian Roulette to decide which frame to evict */
        pfn_t unprotected_found = NUM_FRAMES;
        for (pfn_t i = 0; i < num_entries; i++)
        {
            if (!frame_table[i].protected)
            {
                unprotected_found = i;
                if (prng_rand() % 2)
                {
                    return i;
                }
            }
        }
        /* If no victim found yet take the last unprotected frame
           seen */
        if (unprotected_found < NUM_FRAMES)
        {
            return unprotected_found;
        }
    }
    else if (replacement == APPROX_LRU)
    {
        pfn_t lru_victim = NUM_FRAMES; // set victim arbitrarily, 
        uint8_t min_ref_counter = UINT8_MAX; // set minimum to max integer, so that any value less is selected

        for(pfn_t i = 1; i < num_entries; i++) { //traverse through the frame table checking if not protected (because system processes are never evicted)  and if the reference counter is less than the minimum counter
            if(!frame_table[i].protected && (frame_table[i].ref_count < min_ref_counter)) {
                
                    min_ref_counter = frame_table[i].ref_count; // if is then set new minimum reference counter
                    lru_victim = i; //set index of frame as victim and returns physical frame number of victim
                
            }
        }
        return lru_victim;
    }
    else if (replacement == CLOCKSWEEP) // second chance replacement 
    {
        for(pfn_t i = last_evicted; i < last_evicted + (2 * NUM_FRAMES); i++) {
 // possible to make two passes
            pfn_t frame_entry = i % NUM_FRAMES;
            fte_t *frame_table_entry = (frame_table + frame_entry); // index frame table at a specific entry i %num_frames

            if(!(*frame_table_entry).protected) { //check if protected because system processes cannot be evicted
                pte_t * page_table_entry = (pte_t * )(mem + (*frame_table_entry).process->saved_ptbr * PAGE_SIZE);  //calculate pte

                if((page_table_entry + (*frame_table_entry).vpn)->referenced) { //check if pte is referenced
                    (page_table_entry + (*frame_table_entry).vpn)->referenced = 0; //if is set to 0 
                } else {
                    last_evicted = frame_entry + 1; //if not set newlast evicted
                    return frame_entry;     
                }
            }
        }
    }
    /* If every frame is protected, give up. This should never happen
       on the traces we provide you. */
    panic("System ran out of memory\n");
    exit(1);
}

/**
 * --------------------------------- PROBLEM 10.2 --------------------------------------
 * Checkout PDF for this problem
 *
 * Updates the associated variables for the Approximate LRU,
 * called every time the simulator daemon wakes up.
 *
 * ----------------------------------------------------------------------------------
 */
void daemon_update(void)
{
    
    for (int i = 0; i < NUM_FRAMES; i++)
        {
            if (frame_table[i].mapped){
                pte_t *temp = (pte_t * )(mem + ((frame_table[i].process)->saved_ptbr * PAGE_SIZE));
                frame_table[i].ref_count = (frame_table[i].ref_count >> 1);
                frame_table[i].ref_count = frame_table[i].ref_count | (temp[frame_table[i].vpn].referenced << 7);
                temp[frame_table[i].vpn].referenced = 0;
            }
        }
}
