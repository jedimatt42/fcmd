A tiny fixed-buffer **stack of byte blobs** with an eviction policy: pushing
onto a full list silently discards the oldest entries to make room. Force
Command uses it for its own bookkeeping; it is exported so programs can build
the same kind of bounded recent-item ring (key logs, undo rings, message
queues) without writing the buffer juggling themselves.

Entries are length-prefixed and stored **inside one flat caller-owned
buffer**; the newest entry always sits at the front.

## Structures

```c
struct List {
  char* addr;      // start of the buffer -- head of the stack
  char* end;       // one past the last used byte
  char* ceiling;   // one past the end of the whole buffer
};

struct ListEntry {
  int length;      // payload byte count
  char data[];     // payload follows immediately; NOT NUL-terminated
};
```

```c
struct List myStack;      // control block, anywhere
char myBuf[1024];         // storage, anywhere (must outlive the List)
```
