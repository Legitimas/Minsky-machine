## Implementation

Minsky machine (Mm) was invented by Marvin Minsky in 1961. Mm is Turing-complete (proved in 1967 by Minsky).

I implemented a lightweight Mm emulator (n-CM) using C language, for educational purposes. The code has a weak parser, decent error handling. Program code is scanned twice, then stored as an abstract program object before execution. Subroutines are called lazily. Since pointer and allocation are added, it is more like a RAM now.

minsky.exe I used was compiled statically on Windows 11.

## Syntax and Meaning

Line index and register index starts at 1.

There are exactly 9 types of commands in your source file (one command per line):

| Mode | Command | Syntax | Meaning |
|---|---|---|---|
| -1 | ERROR | `<ERROR>` | Invalid syntax or semantic |
| 0 | HALT | `h..` | Stop execution and return |
| 1 | INCREMENT | `i.<r>.` | Increase register `<r>` by 1 and continue |
| 2 | JUMP | `j.<r>.<l>` | If register `<r>` is 0, jump to line `<l>`; otherwise, decrease it by 1 and continue |
| 3 | SUBROUTINE | `s.<r>.<p>` | Call subroutine by path `<p>`, store result in register `<r>` and continue |
| - | PRINT | `s.(<r>)?./print` | Println value hold by register `<r>` if register `<r>` empty, then it prints a new line |
| - | ALLOC | `s.<n>./alloc` | Append `<n>` 0 registers, register 1 turns into a pointer holding first new register, that register hold the old value of register 1 |
| - | DEALLOC | `s.<n>./dealloc` | Remove the last `<n>` registers |
| 4 | COPY | `c.<r1>.<r2>` | Copy register `<r1>` to register `<r2>`| 

If register is called as pointer, namely \*r, then it will get value of register r and use inplace of the \*r in the command. For example r1=3, then call i.\*1. will result in i.3.

The program assumes register 1 is the output register. Subroutine collect first registers, copy them and store before executing.

Only instruction i, j, h are primitive, others are support for sake of avoiding cumbersome tasks.

To run:\
Low level
```bash
./minsky (?)?name (integer_input)+
```

High level\*\*
```bash
./minsky (?)?dirname/
```

Debug mode is enabled by adding "?" before the name.
Add ">" at the start of a line to mark debug range: \
-0 marks: full range \
-1 mark : debug at one line\
-2 marks : debug on a range\
-3+ marks : takes 2 first marks, all other marks ignored

You can also add comments to your source code (at least one space separated from the code), like this "i.1.     comment is here" 

Note
\*\*: High level run-mode. A whole complete program is a folder (same dirscope as minsky.exe), containing at least 1 "main" file (entry point), 1 "input.txt" file (input) and recursively all callable subroutines (in this case, do not use absolute path in your src code)

## Limitations

Only support up to INT_MAX (~2*10^9), recursive subroutine calls are expensive. It is "slow". Functions have no headers to describe the expected input.

## Requirements

A physical machine (recompile if you are not using Windows), a text editor (Notepad is enough).

It is convenient to put all functions (files) and the minsky.exe in the same directory scope.

## Credit

Creator: Quy Nhan (version: 7/12/2026)

Creator's note: This is the final version, there will be no new features, only bug fixes.