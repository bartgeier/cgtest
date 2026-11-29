# `cgtest --init` doesn't update mathlib's `cgtest-project.json`

## Status

**Fixed.** The trailing comma is removed from
`examples/mathlib/cgtest/cgtest-project.json`, and `--run` now prints a
warning for a file with a missing or extra comma, then carries on. The
rest of this document describes the problem as it was found.

## Observed symptoms

```
cgtest --init examples/mathlib
  cgtest-project.json: already exists, left unchanged (could not parse it to check for missing fields)
```

`cgtest --run examples/mathlib/cgtest` reads the same file without any
complaint. `--init` is supposed to update an existing `cgtest-project.json`,
so it looks as if the update is broken.

## Cause

The file isn't valid JSON. It has a trailing comma after the last field:

```json
    "test_directories": [
        ".",
        "../tests"
    ],      <-- trailing comma before the closing "}"
}
```

`--run` and `--init` read the file with two different functions:

| | Function | Trailing comma |
|---|---|---|
| `--run` | `cgtest_project_parse()` (`src/cgtest_project.c`) | accepted silently (jsmn's tokenizer is lenient) |
| `--init` | `cgtest_project_scan_optional_fields()` (`src/cgtest_project.c`) | rejected |

`--init` is strict on purpose. It doesn't rewrite the file. It inserts the
missing fields as text before the closing `}`, and that is only safe when
every separator is exactly where valid JSON puts it. The check after the
last field expects `}` and finds `,`
(`cgtest_project_next_nonspace_is(..., '}')` in
`cgtest_project_scan_optional_fields()`). The function returns 0,
`cgtest_create_run()` sets `project_could_not_be_checked`, and
`cgtest_main.c` prints "could not parse it to check for missing fields".
Leaving the file unchanged is the correct reaction to invalid JSON. The
update logic itself works.

## What `--init` updates

`--init` only adds the **optional** fields `msvc` and
`single_translation_unit`, with their default `false`, when they are
missing. It never adds or changes the five required fields and never
touches existing values.

mathlib's file already contains both optional fields. So even with the
comma removed, `--init` has nothing to add and correctly reports
`already exists, left unchanged`.

## Verified

`cgtest --init` on copies of the mathlib file:

| Copy | `--init` output |
|---|---|
| as committed (trailing comma) | `left unchanged (could not parse it to check for missing fields)` |
| trailing comma removed | `left unchanged` (nothing missing) |
| trailing comma and `"msvc"` removed | `added missing field(s)`: `"msvc": false` appended before `}` |

## History

Commit `6d06ec5` ("--init patches missing optional fields into an existing
cgtest-project.json") introduced the comma. Its message says it *removed* a
trailing comma from the mathlib example, but its diff for that file does
the opposite: it changes the last `]` to `],`. The file has been invalid
JSON since then. The mathlib example is the only `cgtest-project.json` in
`examples/` that has the problem.

## Fix

1. The trailing comma in `examples/mathlib/cgtest/cgtest-project.json` is
   removed.
2. `--run` still accepts a file that `--init` rejects, but warns on stderr:
   `cgtest: warning: cgtest-project.json is not valid JSON (missing or extra
   comma); --init cannot update it`. Rejecting the file was decided against,
   because it would break existing projects with such typos.
3. Not done (optional): a more specific `--init` message that says what is
   wrong and where.
