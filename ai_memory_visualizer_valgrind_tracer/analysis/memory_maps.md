# Memory Maps — AI Memory Visualizer

Programs analyzed: `stack_example.c` and `aliasing_example.c` (mandatory), `heap_example.c` (optional).
Built with the provided `Makefile` (`-Wall -Wextra -Werror -pedantic -std=gnu89 -g`) and run normally, without Valgrind.
Addresses below come from a real run on x86-64 Linux; exact values change between runs (ASLR), but the **relative layout** does not.

Legend: **STACK** = automatic storage, lives only while its function frame is active. **HEAP** = `malloc` storage, lives until `free` is called, independent of any function frame.

---

## 1. `stack_example.c` — recursion and stack frames

### Execution points

| # | Point | Memory state change |
|---|-------|---------------------|
| 1 | `main` starts | Frame `main` pushed. No locals, no heap. |
| 2 | `walk_stack(0, 3)` enters | Frame `walk_stack#0` pushed: `depth=0`, `max_depth=3`, `marker=0`. |
| 3 | `dump_frame("enter", 0)` | Frame `dump_frame` pushed **below** `walk_stack#0`: `local_int=100`, `local_buf[16]`, `p_local=&local_int`. Popped on return. |
| 4 | Recursive call `walk_stack(1, 3)` | New frame `walk_stack#1`, `marker=10`. `walk_stack#0` stays alive underneath (paused). |
| 5 | Repeat until `depth=3` | 5 stacked frames at the deepest point: `main`, `walk_stack#0..#3` (+ a temporary `dump_frame`). |
| 6 | `depth=3`: condition `3 < 3` is false | No more recursion. `dump_frame("exit", 3)` runs, then `walk_stack#3` returns and is popped. |
| 7 | Unwinding | Each `walk_stack#k` resumes, calls `dump_frame("exit", k)`, prints its own `marker`, then is popped. |
| 8 | `main` returns | Stack back to empty for this program. |

### Stack map at the deepest point (inside `dump_frame("enter", 3)`)

Stack grows **downward** (higher addresses = older frames):

```
higher addresses
+--------------------------------------+
| main                                 |
+--------------------------------------+
| walk_stack#0  depth=0  marker=0      |  &marker = 0x...98a4
+--------------------------------------+
| walk_stack#1  depth=1  marker=10     |  &marker = 0x...9874
+--------------------------------------+
| walk_stack#2  depth=2  marker=20     |  &marker = 0x...9844
+--------------------------------------+
| walk_stack#3  depth=3  marker=30     |  &marker = 0x...9814
+--------------------------------------+
| dump_frame    local_int=103          |  &local_int = 0x...97c4
|               p_local -> local_int   |  p_local    = 0x...97c4 (same address)
|               local_buf = "D"        |  local_buf  = 0x...97d0
+--------------------------------------+
lower addresses
HEAP: empty (this program never calls malloc)
```

Observed: each recursion level moves `&marker` down by `0x30` (48 bytes) = the size of one `walk_stack` frame plus the call overhead.

### Pointer aliasing

`p_local = &local_int` → `p_local` and `&local_int` print the **same address**. They are aliases: `*p_local` and `local_int` are the same 4 bytes. The alias is valid only while that `dump_frame` call is active.

### Lifetimes

| Object | Storage | Created | Destroyed |
|--------|---------|---------|-----------|
| `marker` (per level) | stack | entry of `walk_stack#k` | return of `walk_stack#k` (after its "exit" print) |
| `local_int`, `local_buf`, `p_local` | stack | entry of each `dump_frame` call | return of that `dump_frame` call |

`marker` of level `k` stays alive **across** the deeper recursive calls, which is why the "exit" line prints the same address and value as the "enter" line. `local_int` and `local_buf` are created and destroyed **twice per level** (once for "enter", once for "exit"). The "exit" call lands at the same address because the stack depth is the same at that point. The memory is reused, not preserved. Its value is the same only because it is recomputed (`100 + depth`).

### AI explanation checked against the real run

| AI claim | Verdict | Correction |
|----------|---------|------------|
| "`local_int` keeps its value between the enter and exit calls of `dump_frame` because it is the same variable." | **Wrong** | The enter and exit calls are **two separate frames**. The first is destroyed on return. The second gets the same address only because the stack pointer is at the same depth again. The value matches only because it is reassigned to `100 + depth`. If `local_int` were left uninitialized, its value would be undefined. |
| "All recursion levels share one `marker` variable." | **Wrong** | Output shows 4 different addresses (`...98a4`, `...9874`, `...9844`, `...9814`). Each call has its own `marker`. |
| "The stack grows upward." | **Wrong on this platform** | Addresses **decrease** with depth (`0x...98a4` → `0x...9814`), so the x86-64 stack grows downward. |

---

## 2. `aliasing_example.c` — aliasing and use-after-free

### Execution points

| # | Line | Memory state change |
|---|------|---------------------|
| 1 | `main` starts | STACK `main`: `a=NULL`, `b=NULL`, `n=5`. |
| 2 | `a = make_numbers(n)` (line 30) | Frame `make_numbers` pushed. `malloc(5 * sizeof(int))` = **20-byte HEAP block** at `0x...32b0`. Filled with `{0, 11, 22, 33, 44}`. Local `arr` holds the address. |
| 3 | `make_numbers` returns | Its frame (`i`, `arr`) is destroyed. The **heap block survives**. Only its address is copied into `a`. Ownership moves to `main` through `a`. |
| 4 | `b = a` (line 34) | **Aliasing**: `a` and `b` both hold `0x...32b0`. One block, two pointers, **zero copies**. |
| 5 | `free(a)` (line 38) | The heap block is released. **Both** `a` and `b` become dangling. `free` does not change either pointer's value. |
| 6 | `b[2]` read (line 42) | **Use-after-free read**. Undefined behavior. |
| 7 | `b[3] = 1234` (line 44) | **Use-after-free write** into memory now owned by the allocator. |
| 8 | `b[3]` read (line 45) | Use-after-free read again. |

### Memory map after `b = a` (line 34)

```
STACK (main)                      HEAP
+------------------+
| n = 5            |
| a = 0x...32b0 ---+----------->  +----+----+----+----+----+
| b = 0x...32b0 ---+----------->  |  0 | 11 | 22 | 33 | 44 |  20 bytes, allocated
+------------------+              +----+----+----+----+----+
                                    [0]  [1]  [2]  [3]  [4]
```

### Memory map after `free(a)` (line 38)

```
STACK (main)                      HEAP
+------------------+
| a = 0x...32b0 ---+----------->  +-----------------------------+
| b = 0x...32b0 ---+----------->  |  FREED (owned by allocator) |
+------------------+              +-----------------------------+
```

Both pointers still contain `0x...32b0`. The address did not change. The memory behind it is no longer the program's.

### Observed output (real run)

```
a=0x...32b0 b=0x...32b0 a[2]=22 b[2]=22
after free(a): b=0x...32b0 (dangling)
reading b[2]=-2108202759
wrote b[3]=1234
```

Valgrind confirms the same lines: invalid read of size 4 at line 42 (8 bytes inside a 20-byte block free'd at line 38), invalid write at line 44, and invalid read at line 45. Note: with gcc 12+, `-Werror` turns the `-Wuse-after-free` warning on lines 44–45 into a build error. The bug is detectable at compile time.

### Ownership and lifetimes

| Object | Storage | Created | Destroyed / invalid |
|--------|---------|---------|---------------------|
| `arr`, `i` | stack (`make_numbers`) | entry of `make_numbers` | its return |
| int block (20 B) | heap | `malloc`, line 12 | `free(a)`, line 38 |
| `a`, `b`, `n` | stack (`main`) | start of `main` | end of `main` |
| validity of `a` / `b` as pointers | — | line 30 / line 34 | **line 38** (dangling from here on) |

Only **one** `free` is correct for this block. Calling `free(b)` after `free(a)` would be a double free, because they are the same block.

### AI explanation checked against the real run

| AI claim | Verdict | Correction |
|----------|---------|------------|
| "`b = a` copies the array, so `b` is still valid after `free(a)`." | **Wrong** | `b = a` copies the **address only** (both print `0x...32b0`). There is one heap block, and freeing it through `a` invalidates `b` as well. |
| "After `free(a)`, reading `b[2]` will still print 22 because the data is still there." | **Wrong (incomplete reasoning)** | The real run printed `-2108202759`. After `free`, glibc reuses the start of the freed chunk for its own bookkeeping (free-list metadata), which overwrites `b[0..3]` bytes. Even when an old value happens to print, the read is still undefined behavior, as Valgrind reports. |
| "`free(a)` sets `a` to NULL." | **Wrong** | `free` receives a copy of the pointer and cannot modify `a`. The output after free still shows `b=0x...32b0`. To prevent reuse, the code must set `a = NULL; b = NULL;` itself. |
| "The program crashes on `b[3] = 1234`." | **Misleading** | It does **not** crash. The write lands in memory still mapped to the process, so it silently corrupts allocator data. That is more dangerous than a crash because it fails later and elsewhere. |

### Fix

```c
printf("  reading b[2]=%d\n", b[2]);
b[3] = 1234;
printf("  wrote b[3]=%d\n", b[3]);
free(a);
a = NULL;
b = NULL;
```

Use the data through `b` **before** freeing, free once, then clear every alias.

---

## 3. `heap_example.c` (optional) — nested allocations and a leak

### Memory map after both `person_new` calls

```
STACK (main)                HEAP
+---------------+           +-------------------------+     +-----------+
| alice --------+---------> | Person { name, age=30 } |---> | "Alice\0" |  6 B
| bob ----------+---------> | Person { name, age=41 } |---> | "Bob\0"   |  4 B
+---------------+           +-------------------------+     +-----------+
                              16 B each (8 B pointer + 4 B int + 4 B padding)
```

4 heap blocks in total: 2 `Person` structs (16 bytes each on x86-64) + 2 name strings.

### End of program

- `bob`: `free(bob->name)` then `free(bob)`. Correct order: the string is freed **before** the struct that holds its address.
- `alice`: `person_free_partial(alice)` frees only the struct. The 6-byte `"Alice"` string is still allocated, and the only pointer to it (`alice->name`) was inside the freed struct, so it is unreachable. → **definitely lost: 6 bytes in 1 block**.

**AI claim checked:** "The leak is 16 bytes (the Alice struct)." **Wrong.** The struct **is** freed. What leaks is the string it pointed to (6 bytes = 5 chars + `\0`). Fix: `free(p->name);` before `free(p);` inside `person_free_partial`.
