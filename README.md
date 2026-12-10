# Machine

## Implementation

Minsky machine (Mm) was invented by Marvin Minsky in 1961. Mm is Turing-complete (proved in 1967 by Minsky).

I implemented a lightweight Mm emulator (n-CM) using C language, for educational purposes. The code has a weak parser, decent error handling. Program code is scanned twice, then stored as an abstract program object before execution. Subroutines are called lazily. Since pointer and allocation are added, it is more like a RAM now.

run.exe I used was compiled statically on Windows 11.

## Syntax and Meaning

Line index and register index starts at 1.

There are exactly 9 types of instructions in your source file (one command per line):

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
| 5 | VALUATE | `v.<r>.<value>` | Assign register `<r>` with value `<value>`|

If register is called as pointer, namely \*r, then it will get value of register r and use inplace of the \*r in the command. For example r1=3, then call i.\*1. will result in i.3.

The program assumes register 1 is the output register. Subroutine collect first registers, copy them and store before executing.

Only instruction i, j, h are primitive, others are support for sake of avoiding cumbersome tasks.

To run:\
Low level
```bash
./run (?)?name (integer_input)+
```

High level\*\*
```bash
./run (?)?dirname/
```

Debug mode is enabled by adding "?" before the name.
Add ">" at the start of a line to mark debug range: \
-0 marks: full range \
-1 mark : debug at one line\
-2 marks : debug on a range\
-3+ marks : takes 2 first marks, all other marks ignored

You can also add comments to your source code (at least one space separated from the code), like this "i.1.     comment is here" 

Note
\*\*: High level run-mode. A whole complete program is a folder (same dirscope as run.exe), containing at least 1 "main" file (entry point), 1 "input.txt" file (input) and recursively all callable subroutines (in this case, do not use absolute path in your src code)

Only **COPY** mode support pointer in the second arg. Also, you are advised not to use pointer in alloc and dealloc, it can cause unexpected behaviors.

## Limitations

Only support up to INT_MAX (~2*10^9), recursive subroutine calls are expensive. It is "slow". Functions have no headers to describe the expected input (but you can comment). Most errors are not reported properly (As you can see, it's just "return -1;")

# Compiler

## Implementation

This compiler is used to compile a higher language (QN lang) than the Minsky lang. It is written in C++. It's parser is weak, body depth is decided by tab (note that only tabs are allowed, spaces are not allowed, in case you're on VSC, change indentation mode).

**NOTE**: The entension of source code should be *.qn*

## Syntax and Meaning

There are 6 types of statements:

| Keyword | Syntax | Meaning |
|---|---|---|
| FOR | `FOR i x` | i is countup variable, it is not protected, there is another protected countdown variable initialized with x |
| WHILE | `WHILE x` | Looping while x is positive |
| IF | `IF x` | Execute body if x is postive, no else branch |
| RETURN | `RETURN x?` | Return value of x, if no x, it halts the program |
| FUNDECL | `<name> (paramlist)?` | declares a function |
| ASSIGN | `x? = <expr>` | Assign expr to x, if no x, value is dumped (expr can be either variable name, function call, literal, post unary operations ++, \-\- SEE NOTE\*\*) |

There are 2 builtin functions: print and malloc, the syntax is `print x?` and `malloc n`. Array and pointer are supported, they are called pointers in this context, but a better description would be movable reference. For example let p be pointer, then calling p would mean call the object p is pointing to, except for ++. \-\- acting directly on the pointer.

NOTE
\*\*: ASSIGN is the only statement where you can call a function, you cannot nest the calls.

To compile:
```bash
./compile name.qn
```

The output is a folder, you can try zipping it (with xor encoding) into a .minsky file using pack.py service (pack.py service is not portable, as it is written in python). This is only to mimic the exe file creation since my compiler is not equipped with a linker to provide a one file as output.

## Limitations

QN lang has not ultilized the feature of ranged debugging provided by Minsky lang, debugging and importing is incoming features (you should expect one-line-debug and direct import in the first release)

As it stands, this language is only for education purpose, the QN language is no where convient enough to be used practically.

Here is a small list of cons of the current version of QN that you want to take note:

- Negative integer, float, string not supported
- Binary operations not supported (so literally almost all composite expressions do not exist in this language)
- Nested call not supported
- Higher order function not supported
- Debugging not supported
- Importing not supported
- There is no deallocation

## Requirements

A physical machine (recompile if you are not using Windows), a text editor (Notepad is enough).

## Credit

Creator: Quy Nhan (version: 11/12/2026)