# Compiler

## Implementation

This compiler is used to compile a higher language (QN lang) than the Minsky lang. It is written in C++. It's parser is weak, **body depth is decided by tab (note that only tabs are allowed, spaces are not allowed)**.

The register architecture: 
- 1st register for extracting address of newly alloc pointer (kinda deprecated) and return address of all functions.
- 2nd register for read only 0 value.
- 3rd register for actions like swapping, storing temporary objects.
- 4th register for write only values. (trash can)
- 5th+ register : from here, they are all free registers (hence `FREE_INDEX=5`)

**NOTE**: The entension of source code should be *.qn*

## Operators

- UnOp : ++, --, !
- BinOp : +, -, *, ==, /

UnOp must contains a Term, BinOp must contains Terms (meaning BinOp and UnOp are not intertwined)

BinOp has evaluation order from **Right to Left** for all operators. 

## Syntax and Meaning

There are 10 types of statements:

| Keyword | Syntax | Meaning | ExprBound |
|---|---|---|---|
| FOR | `FOR i x` | `i` is countup variable, it is not protected, there is another protected countdown variable initialized with `x` | `x`: Term |
| WHILE | `WHILE x` | Looping while x is positive | `x` : BinTerm |
| IF | `IF x` | Execute body if `x` is postive, no else branch, IF stmt is scoped (decls inside is not visible outside) | `x` : Term |
| RETURN | `RETURN x?` | Return value of `x`, if no `x`, it halts the program | `x` : Term |
| FUNDECL | `<name> (paramlist)?` | declares a function | `paramlist` : list[non-pointer Term] |
| ASSIGN | `x? = <expr>` | Assign expr to `x`, if no `x`, value is dumped (expr can be either variable name, function call, literal, post unary operators ++, \-\- SEE NOTE\*\*) | `x` : identifier |
| BREAK | `BREAK` | Breaking loop | None |
| CONTINUE | `CONTINUE` | Continuing loop | None |
| POINTTO | `p -> x` | Actual assignment for pointers, if `x` is variable, `p` points to `x`, if `x` is pointer, `p` copies `x` | `p` : Pointer , `x` : non-lit Term |
| ACTION | `ACT .inname p n` | Passing an array to a action function (action function with its name starting with '.') | `p` : Pointer , `n` : Term |

There are 2 builtin functions: print and malloc, the syntax is `print x?` and `malloc n`. Array and pointer are supported, they are called pointers in this context, but a better description would be movable reference. For example let p be pointer, then calling p would mean calling the object/register p is pointing to, except for ++. \-\- acting directly on the pointer by shifting it and -> (pointer assignment). (becareful with these shift operators, your pointer can easily go mad and point to garbage or the architectural pointers)

NOTE
\*\*: ASSIGN is the only statement where you can call a function, you cannot nest the calls.

To compile:
```bash
./compile name.qn
```

The output is a folder, unfortunately, I didn't not implement a linker so I cannot link all into one file. Eh, but you can compress the folder and encode to make it look like an "executable" file if you want. I am thinking about this feature in a far future. Funny enough, in my language, the linking process is in reverse

## Bonus features

- Function always auto return at the end.
- \[Input\] is used to declare input for the main function (example:  \[Input\] 10 0 3), encouraged to put at the top.
-  \[Debug\], this is debug feature, you can only add one of this in a line in the main function.
- Comments starts with "//"

## Limitations

QN lang has not ultilized the feature of ranged debugging provided by Minsky lang, importing is incoming features (you should expect direct import in the first release)

As it stands, this language is only for education purpose, the QN language is no where convient enough to be used practically.

Here is a small list of cons of the current version of QN that you want to take note:

- Negative integer, float, string, char not supported
- Lots of binary operators not supported
- Nested call not supported
- You cannot pass a pointer to a function call (except action function)
- Higher order function not supported
- Multiline debugging not supported
- Importing not supported
- There is no deallocation, you have no control over the memory except malloc
- There is no constant keyword, that is, you have no protection over your defined variables