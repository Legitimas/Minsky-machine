## Minsky Machine

Minsky machine (Mm) was invented by Marvin Minsky in 1961. Mm is (almost*) Turing equivalent (proved in 1967 by Minsky).

Mm is absolutely simple and impractical. Well, it is the great-grandfather of assembly, so you should expect that.

## Implementation

In this mini-project, I implemented a Minsky machine (of abitrary number of registers) using C language, of course for educational purposes.

The code is written very *ad hoc* and compactly, and it is not robust in handling errors (some semantic errors are caught at runtime), but I can ensure its correctness.

## Syntax and Meaning

Line indexing starts at 1. Register index starts at 1.

There are exactly 4 types of commands in your source file, with one command per line:

| Mode | Command | Syntax | Meaning |
|---|---|---|---|
| -1 | ERROR | `<ERROR>` | Invalid syntax will return error instruction |
| 0 | HALT | `h..` | Stop execution and return |
| 1 | INCREMENT | `i.<r>.` | Increase register `<r>` by 1 and continue to the next line |
| 2 | JUMP | `j.<r>.<l>` | If register `<r>` is 0, jump to line `<l>`; otherwise, decrease it by 1 and continue to the next line |
| 3 | SUBROUTINE | `s.<r>.<p>` | Call subroutine by path `<p>`, capture value into register `<r>` and continue to the next line |
| 4 | COPY | `c.<r1>.<r2>` | Copy register `<r1>` to register `<r2>`| 

The program assumes register 1 is the output register. Subroutine copies registers before executing.

Besides regular subroutines, this machine supports builtin calls starting with `/`, there are 3 builtins currently (see v2.md/updatelog for more details) /print ; /alloc ; /dealloc;

To run your source code:

```bash
./minsky (?)?your_source_code_path/name (integer_input)+
```

Example:

```bash
./minsky mod3 0 67
```

The output should be printed to the console. Debug mode is enabled by adding "?" before the path/name.

## Examples

- `mod3` is a modulo 3 calculator.

## Warnings

- As a counter machine, this machine's counter is bounded by INT_MAX, and depending on the code, it might take up to minutes to run, for example, adding 1 billion with 1 billion would be slow although a normal computer can do this instantly.

## See Also

- https://en.wikipedia.org/wiki/Counter_machine

## Credit

Creator: Quy Nhan (version: 4/12/2026)