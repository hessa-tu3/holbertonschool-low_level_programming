# Memory Maps and Lifetime Analysis

## 1. Scope and Methodology

This analysis investigates stack frames, recursion, heap allocation,
pointer aliasing, and use-after-free behavior.

The following programs were examined:

- `stack_example.c`
- `aliasing_example.c`

The programs were compiled using the provided Makefile with:

- `-Wall -Wextra -Werror -pedantic`
- `-std=gnu89`
- `-g`

The programs were first executed normally. The aliasing example was
then examined using Valgrind Memcheck.

---

## 2. Stack Memory Analysis

### 2.1 Execution Flow

The program starts by calling:

    walk_stack(0, 3);

The function recursively calls itself until the depth reaches 3.

The sequence of active `walk_stack` calls is:

    main()
      |
      +-- walk_stack(0, 3)
            |
            +-- walk_stack(1, 3)
                  |
                  +-- walk_stack(2, 3)
                        |
                        +-- walk_stack(3, 3)

When depth equals 3, the recursive condition becomes false.
The function calls then return in reverse order:

    depth 3 -> depth 2 -> depth 1 -> depth 0

This demonstrates Last In, First Out (LIFO) behavior.

### 2.2 Local Variables and Stack Frames

Each invocation of `walk_stack` has its own function activation
and its own local variable `marker`.

The marker values observed were:

| Depth | marker value |
|------:|-------------:|
| 0 | 0 |
| 1 | 10 |
| 2 | 20 |
| 3 | 30 |

The `dump_frame` function also has its own local variables:

- `local_int`: an integer initialized to 100 + depth.
- `local_buf`: a local character array of 16 bytes.
- `p_local`: a pointer initialized with the address of `local_int`.

The pointer assignment is:

    int *p_local = &local_int;

Therefore, `p_local` stores the address of `local_int`.
The observed output confirms that `p_local` and `&local_int`
have the same address in each invocation.

### 2.3 Observed Addresses

The following addresses were captured during one execution:

| Depth | local_int address | local_buf address | marker address |
|------:|-------------------|-------------------|----------------|
| 0 | 0x7ffc150268b4 | 0x7ffc150268c0 | 0x7ffc15026904 |
| 1 | 0x7ffc15026884 | 0x7ffc15026890 | 0x7ffc150268d4 |
| 2 | 0x7ffc15026854 | 0x7ffc15026860 | 0x7ffc150268a4 |
| 3 | 0x7ffc15026824 | 0x7ffc15026830 | 0x7ffc15026874 |

As recursion gets deeper, the observed addresses decrease.
This is consistent with a downward-growing stack on this environment.

The difference between consecutive `local_int` addresses is
0x30 (48 bytes). This is an observed address difference; it does
not establish the complete size of a stack frame.

### 2.4 Variable Lifetimes

A recursive call does not immediately destroy the local variables
of its caller.

For example, while `walk_stack(3, 3)` is executing, the calls at
depths 0, 1, and 2 are still active and waiting for the deeper call
to return.

When a function invocation returns, its automatic local variables
reach the end of their lifetimes.

The variables inside `dump_frame` have shorter lifetimes:
they exist during that particular `dump_frame` invocation and
their lifetimes end when that function returns.

No dynamic heap allocation is performed in `stack_example.c`.

---

## 3. Heap Memory and Pointer Aliasing Analysis

### 3.1 Heap Allocation

The `make_numbers` function allocates memory using:

    arr = (int *)malloc((size_t)n * sizeof(int));

The value of `n` is 5.

In this execution environment, an `int` occupies 4 bytes.
Therefore, the allocation requests:

    5 * 4 = 20 bytes

The allocated array is initialized as follows:

| Index | Value |
|------:|------:|
| 0 | 0 |
| 1 | 11 |
| 2 | 22 |
| 3 | 33 |
| 4 | 44 |

The pointer variable `arr` is local to `make_numbers`, but the
dynamically allocated memory remains allocated after the function
returns. The returned pointer allows `main` to access that allocation.

### 3.2 Pointer Aliasing

In `main`, the program executes:

    a = make_numbers(n);
    b = a;

The assignment `b = a` copies the pointer value (the address).
It does not allocate another array or copy the array elements.

Both pointers therefore refer to the same heap allocation:

    a --------+
              |
              v
        Heap allocation
        [0] [11] [22] [33] [44]
              ^
              |
    b --------+

Before the allocation is freed:

    a[2] == 22
    b[2] == 22

A modification through either valid alias would be visible through
the other pointer because both refer to the same object.

### 3.3 Use-After-Free

The program executes:

    free(a);

This ends the lifetime of the allocated array.

The `free` operation does not automatically update other pointer
variables that previously stored the same address. In particular,
`b` is not automatically set to `NULL`.

The subsequent operations access the released allocation:

    printf("  reading b[2]=%d\n", b[2]);
    b[3] = 1234;
    printf("  wrote b[3]=%d\n", b[3]);

These operations cause use-after-free errors.

After the allocation has been freed, the program must not read
from or write to the released memory through `b`.

The behavior is undefined, so the output is not guaranteed.

---

## 4. Valgrind Evidence

The aliasing example was executed with:

    valgrind --leak-check=full --track-origins=yes ./aliasing_example

Valgrind 3.18.1 reported three memory access errors.

### 4.1 Invalid Read at Line 42

Valgrind reported:

    Invalid read of size 4
    aliasing_example.c:42

The invalid read occurs when the program evaluates:

    b[2]

The reported address was 8 bytes inside a freed block of 20 bytes.

This offset is consistent with the third array element:

    2 * sizeof(int) = 2 * 4 = 8 bytes

### 4.2 Invalid Write at Line 44

Valgrind reported:

    Invalid write of size 4
    aliasing_example.c:44

The invalid write occurs at:

    b[3] = 1234;

The reported address was 12 bytes inside the freed block:

    3 * sizeof(int) = 3 * 4 = 12 bytes

### 4.3 Invalid Read at Line 45

Valgrind reported another:

    Invalid read of size 4
    aliasing_example.c:45

This occurs when the program evaluates `b[3]` to print its value
after the invalid write.

### 4.4 Allocation and Deallocation History

Valgrind traced the allocation to:

    malloc
    make_numbers (aliasing_example.c:12)
    main (aliasing_example.c:30)

It traced the deallocation to:

    free
    main (aliasing_example.c:38)

The report confirms that the invalid accesses happen after the
same 20-byte block has been freed.

The relevant summary was:

    in use at exit: 0 bytes in 0 blocks
    total heap usage: 2 allocs, 2 frees, 1,044 bytes allocated
    All heap blocks were freed -- no leaks are possible
    ERROR SUMMARY: 3 errors from 3 contexts

There were no outstanding heap allocations at process exit,
but there were still three invalid memory accesses.

This demonstrates that having no reported memory leaks does not
mean that a program is free from memory safety errors.

---

## 5. Comparing Normal Execution and Valgrind

During normal execution, reading `b[2]` after `free(a)` produced:

    -1757369222

During the Valgrind execution, the same invalid read displayed:

    22

The different results do not indicate that either execution is safe.

The program performs an invalid access after the allocation's
lifetime has ended. This is undefined behavior, and its result
cannot be relied upon.

Valgrind detects the invalid access even when the program happens
to display the original value.

A program can appear to work while still containing memory errors.

---

## 6. Critical Review of AI-Assisted Analysis

An initial simplified stack visualization showed the recursive
`walk_stack` calls but did not explicitly show the additional
`dump_frame` function activation.

This was incomplete.

Whenever `dump_frame` is executing, its own function activation
and local variables are also active. The conceptual call stack
therefore includes the active `dump_frame` call above the
currently active `walk_stack` calls.

Another important limitation is that the observed 48-byte
difference between consecutive `local_int` addresses must not
be interpreted as the complete size of a stack frame.

It is only the difference between the observed addresses of
corresponding local variables in two recursive invocations.
The compiler, architecture, alignment, and generated machine code
affect the actual stack layout.

The corrected analysis distinguishes observed address values
from assumptions about the complete physical stack layout.

---

## 7. Conclusions

The experiments demonstrate the following concepts:

1. Recursive function calls maintain separate local variable
   instances while their invocations are active.

2. The observed stack addresses decrease as recursion gets deeper
   in this execution environment.

3. A pointer assignment copies an address, not the allocated
   object's contents.

4. Multiple pointers can alias the same heap allocation.

5. Calling `free` ends the lifetime of the allocated object.
   Other aliases do not become safe automatically.

6. Reading or writing through a pointer to freed memory causes
   undefined behavior.

7. Valgrind can identify invalid reads and writes and trace them
   back to the allocation and deallocation locations.

8. A clean leak summary does not prove that all memory accesses
   were valid.

Valgrind is a dynamic analysis tool: it reports errors encountered
during the executed run. It does not prove that every possible
execution path is free of memory errors.
