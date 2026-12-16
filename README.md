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

# VSCode Extension
This repo includes a vscode extension for .qn files with:
- Syntax highlighting and custom .qn file icon
- Auto-indentation (4-width tabs) & code folding
- One-click ▶ Run QN File button in the top-right editor bar

To install:
```bash
code --install-extension editors/qnlang-0.0.1.vsix
```
To uninstall:
```bash
code --uninstall-extension legitimas2006.qnlang
```

## Credit
Creator: Quy Nhan (version: 16/12/2026)