# Simple Calculator

A terminal-based interactive calculator written in C.

## Compile

```
gcc -Wall -Werror -Wextra -pedantic -std=gnu89 calculator.c -o calculator
```

## Run

```
./calculator
```

## Supported operations

| Option | Operation |
|--------|-----------|
| 1 | Add (A + B) |
| 2 | Subtract (A - B) |
| 3 | Multiply (A * B) |
| 4 | Divide (A / B) |
| 0 | Quit |

The menu is shown again after each operation until `0` is chosen.

## Numeric behavior

- Menu options and operands are read as integers with `scanf("%d", ...)`.
- All results are integers. Division uses C integer division, so the result is truncated toward zero (e.g. `7 / 2` gives `3`).
- Dividing by zero prints `Error: division by zero` and returns to the menu.

## Input validation

- A menu option outside `0`-`4` prints `Invalid choice` and the menu is shown again.
- `scanf` returns the number of values it successfully read. If it does not read a number (for example the user types `x` or reaches end of input), the program stops and prints `Bye!` instead of looping forever.

## Known limitations

- Non-numeric input is not recovered from: the program exits instead of asking again.
- Integer overflow is not detected for very large operands.
- Decimal operands are not supported.
