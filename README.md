# Pendu

Hangman in the terminal, in French, with a 17,000-word list. Plain C++17, no dependencies.

[![CI](https://github.com/guilyx/Pendu/actions/workflows/ci.yml/badge.svg)](https://github.com/guilyx/Pendu/actions/workflows/ci.yml)
[![License: BSD-3-Clause](https://img.shields.io/badge/license-BSD--3--Clause-8b95f0?style=flat)](LICENSE)
[![C++17](https://img.shields.io/badge/C%2B%2B-17-8b95f0?style=flat)](CMakeLists.txt)

![A real game of Pendu: the word "dilater" found in 10 turns with 3 lives left](docs/screenshot.png)

## Learn from this project

A small game that shows how to keep the rules apart from the terminal so they can be tested. Flashcards and exercises: **[docs/LEARNING.md](docs/LEARNING.md)**.

## Play

You need CMake 3.16+ and a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build
./build/pendu
```

| Option | What it does |
| :--- | :--- |
| `--length N` | only words with N letters |
| `--lives N` | wrong guesses allowed (default 6) |
| `--seed N` | fixed seed, same word every time |
| `--words FILE` | your own list, one word per line |

Type one letter per turn. `E`, `e` and `é` are the same letter. A letter you already played costs nothing.

## Test

```bash
ctest --test-dir build --output-on-failure
```

Unit tests for the rules, plus two whole games piped through stdin and checked line by line.

## Layout

```
src/game.*    the rules: guesses, lives, win/lose (no I/O)
src/text.*    lowercase + accent folding for input and words
src/words.*   load the list, pick a word
src/main.cpp  the terminal: options, prompts, the gallows
data/         liste_francais.txt
tests/        unit tests + scripted games
```

## History

Written in 2019 with Qt (`QString`, `QTextStream`, a qmake `.pro`). In 2026 it moved to standard C++17 and CMake, gained a lose condition, input checks, accent folding and tests.

## License

[BSD 3-Clause](LICENSE)
