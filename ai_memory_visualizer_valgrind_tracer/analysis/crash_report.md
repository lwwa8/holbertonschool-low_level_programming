# Crash Report — `crash_example.c`

## 1. Description of the crash

| Item | Observation |
|------|-------------|
| Program | `crash_example` (built with the provided `Makefile`: `-Wall -Wextra -Werror -pedantic -std=gnu89 -g`) |
| Build | Compiles with **no warnings**. The compiler does not detect this bug. |
| Run result | Terminated by **signal 11 (SIGSEGV)**, shell exit status **139** (128 + 11) |
| Faulting line | **Line 32**: `nums[0] = 42;` |
| Faulting address | **`0x0`** |
| Faulting operation | A **write** of 4 bytes (one `int`) |
| Reproducibility | **Deterministic.** It crashes on every run, because `n = 0` is hard-coded. |

Valgrind confirms the exact operation and address:

```
Invalid write of size 4
   at 0x10928A: main (crash_example.c:32)
 Address 0x0 is not stack'd, malloc'd or (recently) free'd

Process terminating with default action of signal 11 (SIGSEGV)
 Access not within mapped region at address 0x0
   at 0x10928A: main (crash_example.c:32)
```

Key reading of this output:
- "**Invalid write of size 4**" → the program stores an `int`. It does not read one. The crash happens before the `printf` on line 34 is ever reached.
- "**Address 0x0**" → the pointer used is `NULL`.
- "**not stack'd, malloc'd or (recently) free'd**" → this is **not** a use-after-free and **not** a heap overflow. The address never belonged to any object.

## 2. Root cause analysis

The root cause is an **unchecked `NULL` return value**. A function reports failure by returning `NULL`, and the caller uses the result as if it were always valid.

Full causal chain, from code to fault:

1. **Line 25:** `main` sets `n = 0`.
2. **Line 30:** `main` calls `allocate_numbers(0)`.
3. **Lines 9–10:** inside `allocate_numbers`, the guard `if (n <= 0)` is **true** (0 ≤ 0), so the function returns `NULL` **before** `malloc` is ever called. This is the function's documented error path: there is nothing to allocate for zero elements.
4. **Line 30:** `nums = NULL`. No heap memory exists for `nums`. Valgrind's heap summary confirms that the only allocation in the whole run is libc's 4,096-byte `stdout` buffer. The program itself allocated nothing.
5. **Line 32:** `nums[0] = 42` is evaluated as `*(nums + 0) = 42` → `*(NULL) = 42`. This is a **write to address 0x0**.
6. The CPU issues the store to virtual address `0x0`. The operating system **never maps page 0** in a process's address space (Linux reserves the low pages, controlled by `vm.mmap_min_addr`), precisely so that `NULL` accesses fault. The MMU finds no valid mapping and raises a **page fault**.
7. The kernel cannot resolve the fault (the address is not part of any valid memory region), so it delivers **SIGSEGV** to the process.
8. `crash_example` installs no handler for SIGSEGV, so the default action applies: the process is **terminated** (exit status 139), and lines 34–37 never run.

**Category of undefined behavior:** **NULL pointer dereference** (C standard: the behavior of applying `*` or `[]` to a null pointer is undefined). The SIGSEGV is how Linux on x86-64 happens to *manifest* this undefined behavior. The language guarantees nothing. On a system without memory protection (for example, some microcontrollers), the same write could silently overwrite whatever is at address 0.

## 3. Why the memory access is invalid

| Question | Answer |
|----------|--------|
| Which object is accessed? | **None.** `nums` does not point to any object. `NULL` is by definition a pointer that compares unequal to the address of every object. |
| Is it a lifetime problem? | No. There is no object whose lifetime ended. The block was **never created**: `malloc` was never called for it. |
| Is it an out-of-bounds problem? | Not in the usual sense. There are no bounds, because there is no array. Even index 0 is invalid. |
| Why is address 0 specifically unusable? | The OS deliberately leaves page 0 unmapped, so any access through `NULL` traps immediately instead of corrupting memory. |

Memory state at line 32:

```
STACK (main)                     HEAP
+------------------+
| n    = 0         |             (no block for nums — malloc was never called)
| nums = 0x0 ------+---> address 0x0: unmapped page → write traps → SIGSEGV
+------------------+
```

## 4. Critique of AI-provided explanations

An AI assistant was asked: *"Why does this program crash? Propose causes and fixes."* Each suggestion was checked against the code, the memory state, and the Valgrind output.

| # | AI suggestion | Verdict | Reasoning |
|---|--------------|---------|-----------|
| 1 | "`malloc(0)` returns `NULL`, and writing to it causes the crash." | **Incorrect** | `malloc` is **never called**. The guard on lines 9–10 returns `NULL` *before* line 12. Also, `malloc(0)` is implementation-defined: glibc returns a **unique non-NULL pointer** to a zero-size block. Writing through that would be a *heap overflow* reported as "0 bytes after a block of size 0", not a write to `0x0`. Valgrind shows "Address 0x0 is not … malloc'd", which rules this out. |
| 2 | "The crash happens at line 34 when `printf` reads `nums[0]`." | **Incorrect** | Valgrind reports an **Invalid write** at **line 32**. The process is killed there, so line 34 never executes. |
| 3 | "The program also leaks `nums` because `free(nums)` is never reached." | **Incorrect** | Nothing was allocated for `nums`, so there is nothing to leak. Valgrind's heap summary reports **1 alloc / 0 frees / 4,096 bytes**, which is libc's `stdout` buffer, listed as "still reachable", not a program leak. (And even if `free(nums)` were reached, `free(NULL)` is a defined no-op.) |
| 4 | "Increase the stack size, it may be a stack overflow." | **Incorrect / speculative** | That hint is generic Valgrind boilerplate printed with every SIGSEGV. There is no recursion and no large local array. The faulting address is exactly `0x0`, not an address near the stack limit. |
| 5 | "`allocate_numbers` returned `NULL` because `n = 0`, and `main` dereferences it without checking. Add a `NULL` check after the call." | **Correct** | Matches the code (lines 9–10, 30, 32), the faulting address (`0x0`), and the access type (write). This is the root cause. |
| 6 | "Change `n <= 0` to `n < 0` so `allocate_numbers(0)` allocates memory." | **Partially correct, misleading** | It would hide the symptom but not fix the defect. It would then call `malloc(0)` and `nums[0] = 42` would write **past the end of a 0-byte block**, which is a different undefined behavior (heap overflow), still a bug. The real defect is in `main`: it does not handle the error return. |

**Summary of the critique:** the AI correctly identified the root cause once (suggestion 5), but surrounded it with plausible-sounding speculation. Three suggestions were ruled out directly by the Valgrind output (**write** vs. read, **line 32** vs. 34, **address 0x0** vs. heap block), and one by reading lines 9–10 of the code. Suggestion 6 shows the danger of fixes that "make the crash go away" without addressing why it happened.

Side observation: when the output is redirected (not a terminal), the two `printf` lines on 27–28 may **not** appear at all. `stdout` is then fully buffered, and the buffer is never flushed because the process is killed by a signal. A missing message does not mean the crash happened earlier in the program.

## 5. Suggested fix (optional, clearly labeled)

> **Suggested fix — not required by the task.**

Check the return value before using it, and handle the error path:

```c
nums = allocate_numbers(n);
if (nums == NULL)
{
    printf("  allocation failed or n <= 0\n");
    return 1;
}

nums[0] = 42;
printf("  nums[0]=%d\n", nums[0]);

free(nums);
return 0;
```

With `n = 0` the program now exits cleanly with status 1 instead of crashing. With `n > 0` it behaves as intended, and Valgrind reports "All heap blocks were freed".
