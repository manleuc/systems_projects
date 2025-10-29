#include "mmu.h"
#include "pagesim.h"
#include "swapops.h"
#include "stats.h"

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"

/**
 * --------------------------------- PROBLEM 6 --------------------------------------
 * Checkout PDF section 7 for this problem
 *
 * Page fault handler.
 *
 * When the CPU encounters an invalid address mapping in a page table, it invokes the
 * OS via this handler. Your job is to put a mapping in place so that the translation
 * can succeed.
 *
 * @param addr virtual address in the page that needs to be mapped into main memory.
 *
 * HINTS:
 *      - You will need to use the global variable current_process when
 *      altering the frame table entry.
 *      - Use swap_exists() and swap_read() to update the data in the
 *      frame as it is mapped in.
 * ----------------------------------------------------------------------------------
 */
void page_fault(vaddr_t addr)
{
   //get pte for faulting virtual address
   vpn_t vpn = vaddr_vpn(addr);
   pte_t *pt_entry = (pte_t *)(mem + PTBR * PAGE_SIZE) + vpn;
   // pfn of new frame
   pfn_t pfn = free_frame();
   
      if(swap_exists(pt_entry)) {
      swap_read(pt_entry, new_addr);
   } else {
      memset(new_addr, 0, PAGE_SIZE);
   }
   
   //update pte to pt to new frame
   (*pt_entry).pfn = pfn; // get pfn of new frame
   (*pt_entry).valid = 1;
   (*pt_entry).dirty = 0;
   (*pt_entry).referenced = 1;
   
   //get frame table entry
   fte_t *ft_entry = frame_table + pfn;
   (*ft_entry).protected = 0;
   (*ft_entry).mapped = 1;
   (*ft_entry).process = current_process;
   (*ft_entry).vpn = vpn;
   (*ft_entry).ref_count = 0;

   //new address of frame
   uint8_t *new_addr = mem + pfn * PAGE_SIZE;

   stats.page_faults++;
}

#pragma GCC diagnostic pop
