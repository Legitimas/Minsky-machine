# Requirements
- With source code provided, this should work on any OS, but Windows is preferred.
- If you are not into dev work, use executable files, directly, no dependencies required (may only works for Windows).
- Read the document carefully.

# How to use
For normal users:
- Write your source file (in QN lang)
- Compile with compile.exe (`./compile your_program_name.qn`)
- Run with run.exe (`./run your_program_name/`)
- Or use helper car.ps1 (compile and run) (`./car your_program_name.qn`)

For developers (except those who hate my absolutely-monolithic design):
- Write your code in machine.c and compiler.cpp 
- Compile with refresh.ps1 (`/refresh`)
- Test with (`/test` or `/test -Record`)

## Credit
Creator: Quy Nhan (version: 16/12/2026)