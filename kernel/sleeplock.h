// Long-term locks for processes
struct sleeplock {
  int inode_lock;     // Eligible for the bounded CPU quota safeguard
  uint locked;        // Is the lock held?
  struct spinlock lk; // spinlock protecting this sleep lock

  // For debugging:
  char *name; // Name of lock.
  int pid;    // Process holding lock
};
