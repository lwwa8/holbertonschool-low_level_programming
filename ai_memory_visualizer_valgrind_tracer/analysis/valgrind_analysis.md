# Valgrind Analysis — AI Memory Tracer

Programs analyzed: `heap_example.c` and `aliasing_example.c`.
Command used for each binary (built with `-g` so Valgrind can report file and line):

```
valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./<program>
```

Note on building `aliasing_example`: with gcc 12 or later, the Makefile's `-Werror` turns the compiler's `-Wuse-after-free` warning (lines 44–45) into a build error. For this analysis it was built with the same flags minus `-Werror`, so Valgrind could observe the runtime behavior. The compiler warning is itself an early detection of the same bug Valgrind reports below.

Summary of findings:

| Program | Valgrind error | Count | Classification |
|---------|---------------|-------|----------------|
| `heap_example` | definitely lost: 6 bytes in 1 block | 1 | Memory leak, caused by lost ownership |
| `aliasing_example` | Invalid read of size 4 | 2 | Use-after-free (read through a dangling alias) |
| `aliasing_example` | Invalid write of size 4 | 1 | Use-after-free (write through a dangling alias) |

No "uninitialized value" errors were reported for either program (`--track-origins=yes` found nothing): every variable is assigned before it is read.

---

## 1. `heap_example.c`

### Valgrind output (relevant part)

```
in use at exit: 6 bytes in 1 blocks
total heap usage: 5 allocs, 4 frees, 4,138 bytes allocated

6 bytes in 1 blocks are definitely lost in loss record 1 of 1
   at 0x4846828: malloc (vg_replace_malloc.c)
   by 0x109211: person_new (heap_example.c:21)
   by 0x1092FA: main (heap_example.c:51)

LEAK SUMMARY:
   definitely lost: 6 bytes in 1 blocks
```

### Reading the numbers

- **5 allocs**: 4 come from the program (2 `Person` structs + 2 name strings). The 5th is the 4,096-byte `stdout` buffer that `printf` allocates internally. That is why "4,138 bytes allocated" is much larger than the program's own data (2 × 16 + 6 + 4 = 42 bytes, and 42 + 4,096 = 4,138).
- **4 frees**: `bob->name`, `bob`, `alice`, and the libc buffer. The one missing free is the leak.

### Error: definitely lost, 6 bytes

| Question | Answer |
|----------|--------|
| Type of error | Memory leak, **definitely lost** |
| Memory object | The `"Alice"` name string: `malloc(len + 1)` with `len = 5` → **6 bytes**, allocated at **line 21** inside `person_new`, called from **line 51** (`alice = person_new("Alice", 30)`) |
| Lifetime violation | The block outlives every pointer to it. It is never freed, and its only owner is lost. |

**Causal chain:**

1. Line 21: `p->name` receives the 6-byte heap block. The only pointer to it is stored **inside** the `Person` struct (also on the heap).
2. Line 69: `person_free_partial(alice)` executes `free(p)` at line 41. This frees the 16-byte struct, but not `p->name`.
3. After line 41, the struct's memory is no longer valid, so the field `name` that held the string's address no longer exists as a valid object. No pointer to the string remains anywhere in the program (stack, globals, or live heap).
4. At exit, Valgrind scans memory, finds no reference to the 6-byte block, and classifies it as **definitely lost**.

This is a **leak due to lost ownership**: freeing the parent object destroyed the only reference to the child object.

**Why "definitely" and not "indirectly" lost:** "indirectly lost" means a block is only reachable from another block that is itself lost. Here the parent struct was **freed**, not lost, so the string has no lost parent. It is directly unreachable → definitely lost.

**Contrast with `bob`** (lines 66–67): `free(bob->name)` runs **before** `free(bob)`. The child is freed while the parent still holds its address, so no leak. This is the correct order.

**Fix (not required, shown to confirm the diagnosis):**

```c
static void person_free_partial(Person *p)
{
    if (!p)
        return;
    free(p->name);
    free(p);
}
```

With this change, the leak disappears and Valgrind reports "All heap blocks were freed".

---

## 2. `aliasing_example.c`

### Memory objects involved

- One heap block of **20 bytes** (`5 * sizeof(int)`), allocated at **line 12** inside `make_numbers`, called from **line 30**.
- Two stack pointers in `main`, `a` and `b`. After `b = a` (line 34) both hold the **same address**: they are aliases of one block.
- The block is freed at **line 38** through `a`. From that point, `a` **and** `b` are dangling pointers.

Byte offsets in the block: `b[0]` = +0, `b[1]` = +4, `b[2]` = +8, `b[3]` = +12, `b[4]` = +16.

### Error 1: Invalid read of size 4 (line 42)

```
Invalid read of size 4
   at 0x1092F5: main (aliasing_example.c:42)
 Address 0x4a7f088 is 8 bytes inside a block of size 20 free'd
   at 0x484988F: free
   by 0x1092D1: main (aliasing_example.c:38)
 Block was alloc'd at
   at 0x4846828: malloc
   by 0x1091E4: make_numbers (aliasing_example.c:12)
   by 0x109272: main (aliasing_example.c:30)
```

| Question | Answer |
|----------|--------|
| Type | **Use-after-free read** |
| Object | `b[2]`: 4 bytes (`int`) at offset **+8** of the 20-byte block → matches "8 bytes inside a block of size 20" |
| Lifetime violation | The block's lifetime ended at line 38 (`free(a)`). Line 42 reads it through the alias `b`, which was never updated. |

The three stack traces tell the full lifetime story: **where** the bad access happened (line 42), **where** the block died (line 38), and **where** it was born (line 12, via line 30).

### Error 2: Invalid write of size 4 (line 44)

```
Invalid write of size 4
   at 0x109315: main (aliasing_example.c:44)
 Address 0x4a7f08c is 12 bytes inside a block of size 20 free'd
```

| Question | Answer |
|----------|--------|
| Type | **Use-after-free write** |
| Object | `b[3]`: offset **+12** → "12 bytes inside a block of size 20" |
| Lifetime violation | Writes `1234` into memory that the allocator owns after line 38. |

This is the most dangerous of the three. A write can corrupt allocator metadata or, if the block has been reused, another object's data. Outside Valgrind, the effect may only appear much later, in unrelated code.

### Error 3: Invalid read of size 4 (line 45)

```
Invalid read of size 4
   at 0x109323: main (aliasing_example.c:45)
 Address 0x4a7f08c is 12 bytes inside a block of size 20 free'd
```

| Question | Answer |
|----------|--------|
| Type | **Use-after-free read** |
| Object | `b[3]` again (offset +12), read back in the `printf` argument |
| Lifetime violation | Same as error 1. Writing at line 44 does not "revive" the block. It is still freed memory. |

### Heap summary

```
in use at exit: 0 bytes in 0 blocks
All heap blocks were freed -- no leaks are possible
```

There is **no leak**. The block was freed exactly once. The bug is not "forgetting to free" but "using after free": the program freed the block too early, while an alias still intended to use it.

**Correct ownership:** one block → exactly one `free`, after the **last** use through **any** alias, then set every alias to `NULL`:

```c
printf("  reading b[2]=%d\n", b[2]);
b[3] = 1234;
printf("  wrote b[3]=%d\n", b[3]);
free(a);
a = NULL;
b = NULL;
```

---

## 3. AI explanations checked against code, memory maps and Valgrind

An AI assistant was used to produce a first interpretation of each Valgrind report. Each claim was then checked against the source code, the memory maps from Task 0, and the actual output.

### AI claim 1 (heap_example)

> "Valgrind reports a leak because `alice` is never freed. You should add `free(alice)` at the end of `main`."

**Verdict: Incorrect.**

- `alice` **is** freed: `person_free_partial(alice)` at line 69 calls `free(p)` at line 41.
- The Valgrind stack trace points to **line 21** (`p->name = malloc(len + 1)`), not line 14 (`malloc(sizeof(Person))`). The leaked block is the **name string**, not the struct.
- The size also proves it: the leak is **6 bytes** (`"Alice"` + `'\0'`). A `Person` struct is 16 bytes.
- Adding `free(alice)` would make things **worse**: it would be a **double free** of the struct, and the 6-byte leak would still be there.

**Lesson:** read the allocation stack trace and the block size. Do not guess the object from the variable name.

### AI claim 2 (aliasing_example)

> "The program prints `b[2]=22` after the free, so the memory is still valid. Valgrind's warning is a false positive."

**Verdict: Incorrect.**

- Under Valgrind the output was indeed `reading b[2]=22`. But Valgrind **delays reuse** of freed blocks on purpose (it keeps them in a "freed blocks" queue) precisely so it can detect accesses like this. The data survives only because Valgrind is watching.
- Run natively, without Valgrind, the same line printed `reading b[2]=-2108202759`. glibc reuses the start of a freed chunk for its free-list bookkeeping, which overwrites the bytes at offset +8.
- A printed value never proves validity. The access is **undefined behavior** in both cases. The program's output depends on the allocator, not on the C language.

### AI claim 3 (aliasing_example)

> "There are 3 errors because the program frees `a` and then frees `b` again."

**Verdict: Incorrect.**

- The code never calls `free(b)`. There is exactly **one** `free` (line 38).
- Valgrind reports **"2 allocs, 2 frees"** (the program's block + the stdout buffer) and **no** "Invalid free" error, which is what a double free would produce.
- The 3 errors are **2 invalid reads + 1 invalid write**, all through the dangling alias `b`, at lines 42, 44 and 45.

### AI claim 4 (aliasing_example), partially correct

> "Setting `a = NULL` after `free(a)` fixes the bug."

**Verdict: Partially correct.**

- Setting `a = NULL` is good practice, but it does **not** affect `b`. `b` still holds the old address, and lines 42–45 use `b`, not `a`.
- This is exactly the aliasing problem: clearing one alias does not clear the others. The real fix is to use the data **before** freeing, then clear **every** alias (see the fix in section 2).
