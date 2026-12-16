# Helpers

Beside the supplemented `compile.exe`, `run.exe`, you (assumed using Windows), can use `refresh.ps1`, `car.ps1`, `test.ps1`.
- `refresh.ps1` recompiles the compiler and machine code. (lightweight-static style)
```bash
./refresh
```
- `car.ps1` compiles and runs .qn file, then finally remove generated code immediately, it is a good short-cut, no debugging though.
```bash
./car name.qn
```
- `test.ps1` semantically executes refresh.ps1, then car.ps1 (without removing generated code), this works on TEST.qn protected in folder name "CP4dlojdarqi7NvT8w==" which is the Base64 converted form of pseudo-random generated big prime 712470262337189566760628245491 (see https://codeshack.io/decimal-to-base64-converter/ and https://bigprimes.org/ (16/12/26)), TEST.qn is written in a way that checks as many features as possible, so test.ps1 is used to test the compiler and the machine directly (for dev). [The only problem is that if later, import feature is added (which is unlikely), testing system will be "broken" completely]

Run Test:
```bash
./test
```
Record Verified test output:
```bash
./test -Record
```