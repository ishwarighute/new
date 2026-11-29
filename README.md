# Secure Command-Line Calculator in C

A self-contained C11 command-line calculator that validates all user input and protects against signed 64-bit integer overflow/underflow.

## Features (All 5 Task Steps)
1. **Token-by-token parsing** for `+`, `-`, `*`, `/`, and `%`.
2. **Numeric range validation** using `strtoll()` with `errno == ERANGE` and strict format checks.
3. **64-bit `long long` overflow/underflow checks** before every operation (`LLONG_MIN` to `LLONG_MAX`, including `LLONG_MIN / -1` and `LLONG_MIN % -1`).
4. **Clear descriptive error messages** for invalid numbers, unsupported operators, division/modulo by zero, and overflows.
5. **Built-in unit test suite** (`./calculator --test`) covering 28 edge cases.

## Single-Command Compile & Run
```bash
# Compile
gcc -Wall -Wextra -std=c11 calculator.c -o calculator

# Run interactive calculator
./calculator

# Run all 28 unit tests
./calculator --test
```
