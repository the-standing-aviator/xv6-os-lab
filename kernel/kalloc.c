// Physical memory allocator, for user processes,
// kernel stacks, page-table pages,
// and pipe buffers. Allocates whole 4096-byte pages.

#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.
                   // defined by kernel.ld.

struct run {
  struct run *next;
};

struct {
  struct spinlock lock;
  struct run *freelist;
} kmem;

// Superpage (2MB) allocator
#define NSUPERPAGE 16
struct {
  struct spinlock lock;
  void *freelist[NSUPERPAGE];
  int nfree;
} supermem;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  initlock(&supermem.lock, "superpage");
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;
  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE) {
    // Reserve 2MB-aligned blocks for superpage allocation
    if(((uint64)p % SUPERPGSIZE) == 0 &&
       p + SUPERPGSIZE <= (char*)pa_end &&
       supermem.nfree < NSUPERPAGE) {
      supermem.freelist[supermem.nfree++] = p;
      p += SUPERPGSIZE - PGSIZE; // skip the rest of this 2MB block
    } else {
      kfree(p);
    }
  }
}

// Allocate a 2MB-aligned superpage. Returns 0 if none available.
void *
superalloc(void)
{
  void *p;

  acquire(&supermem.lock);
  if(supermem.nfree > 0) {
    p = supermem.freelist[--supermem.nfree];
    release(&supermem.lock);
    memset(p, 5, SUPERPGSIZE); // fill with junk
    return p;
  }
  release(&supermem.lock);
  return 0;
}

// Free a 2MB superpage back to the pool,
// or split into 4KB pages if the pool is full.
void
superfree(void *pa)
{
  if(((uint64)pa % SUPERPGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("superfree");

  acquire(&supermem.lock);
  if(supermem.nfree < NSUPERPAGE) {
    supermem.freelist[supermem.nfree++] = pa;
    release(&supermem.lock);
  } else {
    // Pool is full; split into 4KB pages
    release(&supermem.lock);
    for(char *p = (char*)pa; p < (char*)pa + SUPERPGSIZE; p += PGSIZE)
      kfree(p);
  }
}

// Free the page of physical memory pointed at by pa,
// which normally should have been returned by a
// call to kalloc().  (The exception is when
// initializing the allocator; see kinit above.)
void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  // Fill with junk to catch dangling refs.
  memset(pa, 1, PGSIZE);

  r = (struct run*)pa;

  acquire(&kmem.lock);
  r->next = kmem.freelist;
  kmem.freelist = r;
  release(&kmem.lock);
}

// Allocate one 4096-byte page of physical memory.
// Returns a pointer that the kernel can use.
// Returns 0 if the memory cannot be allocated.
void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r)
    kmem.freelist = r->next;
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk
  return (void*)r;
}
