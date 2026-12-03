## Minsky Machine

Minsky machine (Mm) was invented by Marvin Minsky in 1961. Mm is (almost*) Turing equivalent (proved in 1967 by Minsky).

Mm is absolutely simple and impractical. Well, it is the great-grandfather of assembly, so you should expect that.

## Implementation

In this mini-project, I implemented a Minsky machine using C language, of course for educational purposes.

The code is written very *ad hoc* and compactly, and it is not robust in handling errors (semantic errors are caught at runtime), but I can ensure its correctness.

## Syntax and Meaning

Line indexing starts at 1.

There are exactly 3 types of commands in your source file, with one command per line:

| Command | Syntax | Meaning |
|---|---|---|
| INCREMENT | `i.<r>.` | Increase register `<r>` by 1 |
| JUMP | `j.<r>.<l>` | If register `<r>` is 0, jump to line `<l>`; otherwise, decrease it by 1 and continue to the next line |
| HALT | `h..` | Stop execution and return |

The program assumes register 1 is the input register, initialized with your input (default: 0), and register 2 is the output register, initialized to 0.

To run your source code:

```bash
./minsky (your_source_code_path/name="prog.txt")? (integer_input=0)? (anything)?
```

Example:

```bash
./minsky mod3 67
```

The output should be printed to the console. If `anything` is not empty, debug mode is enabled.

## Examples

- `prog.txt` checks whether `()` is a valid parenthesis sequence (`(` and `)` are encoded as code).
- `mod3` is a modulo 3 calculator.

## See Also

- https://en.wikipedia.org/wiki/Counter_machine

## Credit

Creator: Quy Nhan (version: 3/12/2026)