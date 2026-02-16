# posix-shell-c

A minimal POSIX shell implementation in C, based on the ["Build Your Own Shell" challenge](https://app.codecrafters.io/courses/shell/overview) on [CodeCrafters](https://codecrafters.io).

## Features

- Builtin commands: `echo`, `cd`, `pwd`, `type`, `exit`, `history`
- External command execution
- Output redirection (`>`, `>>`, `2>`, `2>>`)
- Command parsing with quoting (single and double quotes)
- Tab completion
- Command history

## Build

```sh
cmake -B build -S .
cmake --build build
```

## Run

```sh
./build/shell
```
