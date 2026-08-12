// Mutual exclusion lock.
struct spinlock {
  uint locked;       // Is the lock held?

  // For debugging:
  char *name;        // Name of lock.
  struct cpu *cpu;   // The cpu holding the lock.
#ifdef LAB_LOCK
  int nts;
  int n;
#endif
};

#ifdef LAB_LOCK
// Reader-writer lock with writer priority.
struct rwspinlock {
  int readers;              // number of active readers
  int writer;               // 1 if a writer holds the lock
  int writers_waiting;      // number of writers waiting to acquire
  struct spinlock lk;       // protects the above fields
};
#endif
