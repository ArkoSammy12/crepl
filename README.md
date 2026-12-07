# crepl

A simple REPL math expression evaluator written in C

## Usage

Run the built executable to enter the REPL prompt:

```
crepl><math-expression>
```

You can enter numerical operands and the operators `+`, `-`, `*`, `/`, `%`, and `^`. Group expressions with `()`.

Enter `exit` to quit the REPL and exit the program.

## Building

Make sure to have a C compiler that supports the C17 standard installed. Clang is recommended as it is what this project uses.

Clone the project and run the following in the top level directory:

```
cmake -S . -B build
cmake --build build
```

A binary should have then been generated in `/crepl/build/`.

## License

This project is licensed under the [MIT License](LICENSE).
