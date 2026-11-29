# Does a crashing test lose its output on Windows?

## Status

**Not confirmed.** Checked on Linux (no problem there), not yet run on
Windows. This comes from reading the code and from the documented behavior
of the Windows C runtime.

## The suspected problem

The generated runner sets up stdout like this
(`src/cgtest_runner.c`):

```c
setvbuf(stdout, NULL, _IOLBF, 1024);
```

On Linux `_IOLBF` means line buffered: every finished line is written at
once. The Windows C runtime treats `_IOLBF` as **full buffering**: text
stays in the 1024-byte buffer until the buffer is full or the program ends
normally. If a test crashes, the buffered text may be lost - including the
`FAIL:` lines that explain the crash.

Since 0.1.4 failures are printed to stdout, so they go through this buffer
too.

## The test

```c
#include "cgtest.h"
#include <stddef.h>

void test_crash(void)
{
    int *volatile p = NULL;

    EXPECT_TRUE(p != NULL); /* fails and prints FAIL: */
    *p = 1;                 /* then crashes */
}
```

`EXPECT_TRUE` reports the failure but lets the test continue, so the next
line writes through a null pointer and kills the program.

## Run it with MinGW

In the cgtest folder:

1. Build the current version:

   ```
   git pull
   mingw32-make
   ```

2. Create a throwaway project and remove its sample test. The output must
   stay shorter than the buffer, otherwise part of it gets written anyway.

   ```
   build\cgtest --init crashdemo
   del crashdemo\cgtest\test_cgtest_macros.c
   ```

3. Save the test above as `crashdemo\cgtest\test_crash.c`:

   ```
   notepad crashdemo\cgtest\test_crash.c
   ```

4. Run it with redirected output and look at the log:

   ```
   build\cgtest -r crashdemo\cgtest > log.txt 2>&1
   type log.txt
   ```

5. Run it again without redirection and note what appears on screen:

   ```
   build\cgtest -r crashdemo\cgtest
   ```

## Run it with MSVC

Use a Developer Command Prompt, change these two lines in
`crashdemo\cgtest\cgtest-project.json`, and repeat steps 4 and 5:

```json
    "compiler_command": "cl /nologo /Od",
    "msvc": true,
```

`log.txt` then also contains the compiler's own messages.

## Expected output

This is the complete `log.txt` on Linux:

```
== test_crash.c ==
[ RUN      ] test_crash
crashdemo/cgtest/test_crash.c:8: FAIL: EXPECT_TRUE(p != NULL)
```

The path in the `FAIL:` line may look different on Windows.

| Windows shows | Meaning |
|---|---|
| all three lines | no problem |
| nothing, or `[ RUN ]` / `FAIL:` missing | confirmed: the crash loses the buffered output |

## Results

| Compiler | Output to `log.txt` | Output on screen |
|---|---|---|
| MinGW gcc | | |
| MSVC `cl` | | |

## Possible fix, if confirmed

Turn off buffering for the generated runner on Windows (`_IONBF`) and keep
`_IOLBF` elsewhere, or call `fflush(stdout)` after each `[ RUN ]` line and
each failure report. The comment above the `setvbuf` call notes that MSVC
rejects a buffer size of 0 for `_IOLBF`, so test any change with `cl` too.

## Clean up

Delete the `crashdemo` folder and `log.txt`. Don't commit them.
