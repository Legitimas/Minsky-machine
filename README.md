## Minsky machine
Minsky machine (Mm) was invented by Marvin Minsky in 1961. Mm is (almost*) Turing equivalent (proved in 1967 by Minsky). Mm is absolutely simple and impractical. Well, it is the great grandfather of assembly, so you should expect that.
## Implementation
In this mini-project, I implemented Minsky machine using C language, of course for educational purpose. The code is written very adhoc-compactly and it is not robust in handling errors (semantic errors catched in runtime) but I can ensure its correctness.
## Syntax and meaning
Line index starts at 1.
There are exactly 3 types of commands, in your source file, one command per line.
INCREMENT: "i.<r>." -> increase register <r> by 1
JUMP     : "j.<r>.<l>" -> if <r> is 0, jump to line <l>, else decrease by 1 and continue next line
HALT     : "h.." -> stop execution and return
The program assumes register 1 is input initialized with your input (default 0), register 2 is output initialized with 0.
To run your source code: `./minsky (your_source_code_path/name="prog.txt")? (integer_input=0)? (anything)?`,
(example: ./minsky mod3 67)
the output should be printed out to the console, if `anything` is not empty, debug mode is on.
## Examples
prog.txt checks if (()) is valid parentheses ("(" and ")" encoded as code)
mod3 is mod 3 calculator
## See also
*https://en.wikipedia.org/wiki/Counter_machine
## Credit
Creator: Quy Nhan (version: 3/12/2026)