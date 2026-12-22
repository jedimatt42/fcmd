#ifndef _LIST_H
#define _LIST_H 1

#include "banking.h"

struct List {
    char* addr;
    char* end;
    char* ceiling;
};

struct ListEntry {
    int length;
    char data[];
};

// if we add append, and shift, we can call it a list, but for now we just need stack...

void list_init(struct List* list, void* addr, void* ceiling);
void list_push(struct List* list, char* buffer, int length);
void list_pop(struct List* list, char* buffer, int limit);
struct ListEntry* list_get(struct List* list, int index);

/**
 * Binds a list to a flat buffer spanning `[buffer, ceiling)`.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `list` | `struct List*` | Control block to initialize. |
 * | `addr` | `void*` | CPU address of the storage. |
 * | `ceiling` | `void*` | One past the last usable byte (pass `buffer + size`). |
 *
 * **Returns:** nothing. The buffer starts empty; its contents are untouched.
 */
DECLARE_BANKED_VOID(list_init, BANK(1), bk_list_init, (struct List* list, void* addr, void* ceiling), (list, addr, ceiling))
/**
 * Adds a new entry at the head, copying `length` bytes from `buffer`.
 *
 * **Parameters:** as pop, but `length` is exact.
 *
 * **Returns:** nothing.
 *
 * **Details:**
 *
 * - Each entry costs `2 + length` bytes (16-bit length word + payload).
 * - When the buffer is full, entries are **dropped from the oldest end** until
 *   the new one fits. Pushing more bytes than the whole buffer can hold never
 *   succeeds (the trim walks to an empty list); keep pushes clearly smaller
 *   than the allocation.
 * - Every push memshifts the existing contents toward the tail -- O(n). This is
 *   a small-record structure, not a fast path for bulk data.
 *
 * ## Example
 *
 * ```c
 * struct List recent;
 * char recentBuf[256];
 * char line[40];
 *
 * void remember() {
 *   list_push(&recent, line, str_len(line));
 * }
 *
 * int main() {
 *   list_init(&recent, recentBuf, recentBuf + 256);
 *   ...
 *   str_copy(line, "DSK1.NOTES.TXT");
 *   remember();
 *   ...
 *   // peek newest: entry->length is the byte count, payload follows the
 *   // 2-byte length word in the list's buffer
 *   struct ListEntry* e = list_get(&recent, 0);
 *   if (e != 0) {
 *     int n = e->length;
 *     ...
 *   }
 *   list_pop(&recent, line, 39);   // remove newest into line (bounded copy)
 *   return 0;
 * }
 * ```
 *
 * `struct ListEntry` provides a flexible `char data[]` member; index it as
 * `entry->data[i]` for `i` less than `entry->length`. `list_pop` copies the
 * payload out for you when a bounded copy is more convenient.
 *
 * ## See Also
 *
 * - [String API](str.md) -- payload string handling.
 * - [SAMS API](sams.md) -- for growable/unbounded storage needs.
 */
DECLARE_BANKED_VOID(list_push, BANK(1), bk_list_push, (struct List* list, char* buffer, int length), (list, buffer, length))
/**
 * Removes the **newest** entry and copies it out.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `list` | `struct List*` | List to pop from. |
 * | `buffer` | `char*` | Destination for the payload. |
 * | `limit` | `int` | Maximum bytes to copy. |
 *
 * **Returns:** nothing.
 *
 * **Details:** no-ops on an empty list. If `limit` is smaller than the entry,
 * the copy is **truncated with no indication** and no NUL is appended -- fetch
 * the true size first with `list_get(list, 0)->length` when that matters.
 */
DECLARE_BANKED_VOID(list_pop, BANK(1), bk_list_pop, (struct List* list, char* buffer, int limit), (list, buffer, limit))
/**
 * Peeks at an entry without removing it.
 *
 * **Parameters:**
 *
 * | Parameter | Type | Description |
 * | --------- | ---- | ----------- |
 * | `list` | `struct List*` | The list. |
 * | `index` | `int` | `0` = newest, `1` = next-oldest, and so on. |
 *
 * **Returns:** pointer **into the list's buffer** to the entry header (use
 * `entry->length`, then `entry + 1` bytes of data), or `0` when the index runs
 * off the end or the list is empty.
 *
 * **Details:** the pointer is invalidated by any subsequent `list_push`/
 * `list_pop` (entries shift in memory). Copy what you need.
 */
DECLARE_BANKED(list_get, BANK(1), struct ListEntry*, bk_list_get, (struct List* list, int index), (list, index))

#endif
