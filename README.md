# Mila Compiler

A custom compiler built using C++ and LLVM that processes the Pascal-like Mila language and generates LLVM Intermediate Representation (IR). 

## Features
The compiler is built with a custom lexer and a recursive descent parser that constructs an Abstract Syntax Tree (AST) before generating LLVM IR. The implemented language features include:
*   **Data Types:** Support for `integer`, `real`, and `boolean` variables.
*   **Operators:** Basic arithmetic operators, including `div` and `mod`.
*   **Control Structures:** `if` statements, `while` loops, and `for` loops (supporting both `to` and `downto` iterations).
*   **Number Formats:** Pascal-style numeric prefixes, specifically `$` for hexadecimal and `&` for octal formats.

## Dependencies
LLVM (recommended version 19+) including headers. Based on your OS distribution, it will usually be packages like `llvm` and `llvm-dev`. You will also need `git`, `cmake`, `clang`, and `zlib1g-dev`.

**Ubuntu/Debian:**
`sudo apt install llvm llvm-dev clang git cmake zlib1g-dev`

## Building
This project uses a standard CMake toolchain. To compile the project:

1. `mkdir build`
2. `cd build`
3. `cmake .. -DCMAKE_BUILD_TYPE=Debug`
4. `cmake --build .`

## Usage & Demos
The repository is organized with a dedicated `demos` folder, which contains programs specifically designed to showcase the currently implemented compiler features. *(Note: The `samples` directory contains additional files that are used for testing future syntax support).*

To compile and run a program from the `demos` directory, use the built compiler and `clang`:

```bash
./build/mila < ./demos/NAME.mila > out.ll
clang out.ll ./src/fce.c -o prog
```

### Example 1: Prime Number Generator
This program (`primes.mila`) calculates and prints prime numbers up to `n`:

```pascal
program primes; # print primes up to n
var
    n, cur, divis : integer; # divis - divisor
    isPrime : boolean;
begin
    readln(n);
    cur := 2;

    while cur <= n do begin
        isPrime := 1; 
        divis := 2;
        while divis * divis <= cur do begin
            if cur mod divis = 0 then begin
                isPrime := 0;
                break;
            end;
            divis := divis + 1;
        end;

        if isPrime = 1 then begin
            writeln(cur);
        end;

        cur := cur + 1;
    end;
end.
```

### Example 2: Square Root Calculator
This program (`sqrt.mila`) calculates the square root of `n` using a specified number of iterations `I`:

```pascal
program sqrt; #calculate sqrt(n) with I tests
var
    n, guess, diff : real;
    iterations, I : integer;
begin
    readln(n);
    readln(I);
    guess := n div 2.0;

    for iterations := 0 to I do begin
        diff := (guess * guess - n) div (2.0 * guess);
        guess := guess - diff;
    end;

    writeln(guess);
end.
```

## Acknowledgements

* This project was developed as part of the coursework for the BIE-PJP (Programming Languages and Compilers) course at **Czech Technical University (CTU)**.
* The initial project template and directory structure were provided by the university, while the compiler logic (lexer, parser, AST construction, and LLVM IR generation) was implemented independently.
