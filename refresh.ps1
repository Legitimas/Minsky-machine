g++ -std=c++17 -static -s -Os compiler.cpp -o compile
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

gcc -s -static -Os machine.c -o run
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }