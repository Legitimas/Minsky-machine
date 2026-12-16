## Introduction

This is the legacy, pure Minsky machine, that only supports 3 types of instructions (i,j,h).

## Syntax and Meaning

Line and register indexing starts at 1.

There are exactly 3 types of commands in your source file, with one command per line:

| Command | Syntax | Meaning |
|---|---|---|
| INCREMENT | `i.<r>.` | Increase register `<r>` by 1 and continue |
| JUMP | `j.<r>.<l>` | If register `<r>` is 0, jump to line `<l>`; otherwise, decrease it by 1 and continue |
| HALT | `h..` | Stop execution and return |

The program assumes register 1 is the output register.

To run your source code:

```bash
./minsky (?)?your_source_code_path/name (integer_input)+
```

Example:

```bash
./minsky mod3 0 67
```

The output (reg 1) should be printed to the console. Debug mode is enabled by adding "?" before the path/name.