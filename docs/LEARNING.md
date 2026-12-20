# Learning notes: Pendu

Pendu started in 2019 as a small Qt/C++ exercise: a terminal Hangman over a French word list. It is now plain C++17, so it is a compact tour of C++ basics. After reading this you'll know how the game keeps its rules away from the terminal, why that makes it testable, and the classic traps (input, seeding, file paths) the first version fell into.

## Concept map

```mermaid
flowchart LR
  F[data/liste_francais.txt] -->|file I/O + getline| W[words.cpp<br/>load_words]
  W -->|normalize_word| T[text.cpp<br/>accent folding]
  W -->|pick_word + mt19937| G[game.cpp<br/>Game state]
  I[stdin] -->|getline + normalize_guess| M[main.cpp<br/>game loop]
  M -->|guess| G
  G -->|masked, misses, won/lost| M
  X[tests/] -->|no terminal needed| G
```

- **Strings as data**: the secret, the masked word and the tried letters are all `std::string`. [`src/game.cpp`](../src/game.cpp#L21-L42)
- **Vectors**: the word list is a `std::vector<std::string>`, filtered by length. [`src/words.cpp`](../src/words.cpp#L28-L33)
- **File I/O**: `std::ifstream` + `std::getline`, with Windows line endings and blank lines handled. [`src/words.cpp`](../src/words.cpp#L9-L26)
- **RNG seeding**: `std::mt19937` seeded by `std::random_device`, or by `--seed` for a repeatable game. [`src/main.cpp`](../src/main.cpp#L123-L125), [`src/words.cpp`](../src/words.cpp#L34-L38)
- **Game loop state**: one loop, one `Game` object; the loop ends on win, loss, or end of input. [`src/main.cpp`](../src/main.cpp#L130-L158)
- **Input validation + UTF-8**: `"É"` is two bytes; `normalize_guess` turns it into `'e'`. [`src/text.cpp`](../src/text.cpp#L51-L95)
- **Logic vs I/O**: `pendu_core` (a library) has no `cout`; `main.cpp` has no rules. [`CMakeLists.txt`](../CMakeLists.txt)
- **Testing**: a framework-free unit test plus whole games piped through stdin by CTest. [`tests/`](../tests)

## Flashcards

<details>
<summary><b>Q:</b> What does <code>Game</code> know, and what does it not know?</summary>

**A:** It knows the secret, the letters tried, the misses and the turn count. It does not know about `std::cin`, `std::cout`, French messages or the gallows drawing. That is why `tests/test_pendu.cpp` can play a game in three lines with no terminal.
</details>

<details>
<summary><b>Q:</b> Why does <code>guess()</code> return a <code>Verdict</code> instead of printing?</summary>

**A:** Returning a value lets two callers react differently: `main.cpp` prints a sentence, the tests `CHECK` it. The 2019 version returned `-1` for "already played" and the caller printed `"-1 fois"` to the player. An `enum class` makes every case explicit and the compiler warns if a `switch` misses one.
</details>

<details>
<summary><b>Q:</b> Why <code>std::getline</code> and not <code>std::cin &gt;&gt; c</code> for a guess?</summary>

**A:** `>>` skips whitespace and stops at a space, so `"ab"` would quietly become `'a'` then `'b'`, and an empty line is invisible. `getline` takes the whole line, so `normalize_guess` can reject `"ab"`, `""` and `"3"` with a message. See `src/main.cpp` ~line 133.
</details>

<details>
<summary><b>Q:</b> What happens when stdin ends (Ctrl-D, or a pipe runs out)?</summary>

**A:** `std::getline` returns a stream that converts to `false`, and the game prints the word and exits with code 1. The 2019 loop was `while (word not found)` with no end-of-input check, so a closed stdin could never end it.
</details>

<details>
<summary><b>Q:</b> Why is <code>"é"</code> not one <code>char</code>?</summary>

**A:** In UTF-8, `é` (U+00E9) is two bytes: `0xC3 0xA9`. `text.cpp` reads the `0xC3` lead byte and maps the second byte to a plain letter (`fold_c3`, ~line 19). `œ` is `0xC5 0x93` and folds to `"oe"`: two letters, so it's accepted in a word but rejected as a single guess.
</details>

<details>
<summary><b>Q:</b> Why fold accents at all, when the word list has none?</summary>

**A:** The list is already plain ASCII (`chimere`, not `chimère`). A French player still types `é`. Folding both sides with the same function means the guess and the word always meet, and a list with accents would also work.
</details>

<details>
<summary><b>Q:</b> What breaks if you seed with the current time in milliseconds?</summary>

**A:** The 2019 code did `qsrand(QTime::currentTime().msec())`: only 1000 possible seeds, so only 1000 possible games. It also used `qrand() % n`, which is slightly biased when `n` doesn't divide the generator's range. Now: `std::random_device` for the seed, `std::uniform_int_distribution` for the pick.
</details>

<details>
<summary><b>Q:</b> Why have a <code>--seed</code> option at all?</summary>

**A:** Reproducibility. Same seed, same word, so a bug report or a screenshot can be replayed exactly. `test_pick_word` checks that two `mt19937(42)` pick the same word.
</details>

<details>
<summary><b>Q:</b> Spot the bug (2019): <code>QList&lt;QString&gt; mots[25]; mots[word.length()].append(word);</code></summary>

**A:** A word of 25 letters or more writes past the end of the array: undefined behaviour. The list's longest word is 20, so it never showed. Today `words_of_length` filters a `vector` and any length works.
</details>

<details>
<summary><b>Q:</b> Spot the bug (2019): the word file fails to open. What happened next?</summary>

**A:** It printed `"Fichier non trouvé !"` and carried on with no words, then did `qrand() % 0`: division by zero. The path was `"../shared/liste_francais.txt"`, relative to wherever you ran it from. Now the path is absolute (set by CMake), overridable with `--words`, and a missing file exits with a message.
</details>

<details>
<summary><b>Q:</b> Why does a repeated letter not cost a life?</summary>

**A:** It gives the player no new information, so punishing it only punishes typos. `guess()` returns `AlreadyTried` before touching `misses_` or `turns_` (~line 24). `test_repeat_is_free` holds that.
</details>

<details>
<summary><b>Q:</b> How does <code>won()</code> stay O(1)?</summary>

**A:** `found_` counts revealed letters: each hit adds the number of occurrences (`std::count`, ~line 28). Since a letter is only counted once (repeats are refused), `found_ == secret_.size()` exactly when every letter is shown. No need to rebuild the masked string.
</details>

<details>
<summary><b>Q:</b> Complexity: what does one guess cost?</summary>

**A:** O(n) for `std::count` over the secret, plus O(k) for `tried_.find`, where k ≤ 26. `masked()` is O(n·k). For words of 20 letters this is nothing; a `std::bitset<26>` for tried letters would make lookups O(1).
</details>

<details>
<summary><b>Q:</b> Interview classic: what is the best first guess in Hangman?</summary>

**A:** The letter that appears in the most candidate words of that length (not the most frequent letter overall). Filter the list by length and by the pattern so far, count letters per word once, pick the max. This is the "Hangman solver" problem; `words_of_length` is its first step.
</details>

<details>
<summary><b>Q:</b> Interview classic: "Evil Hangman" — how can the computer cheat without lying?</summary>

**A:** Don't pick a word. Keep all candidates; after each guess, group them by where the letter appears and keep the largest group. The answer is always consistent with what was shown. It's a well-known CS assignment (Keith Schwarz, Stanford Nifty Assignments). Here it would replace `secret_` with a word family.
</details>

<details>
<summary><b>Q:</b> What does the CTest <code>play_win</code> test actually check?</summary>

**A:** `tests/play.cmake` runs `pendu` with `tests/data/win.txt` on stdin (`C`, blank line, `3`, `h`, `H`, `É`, …) and compares the whole stdout with `win.expected`. It covers uppercase, invalid input, a repeat and an accent in one real game.
</details>

<details>
<summary><b>Q:</b> Why is <code>pendu_core</code> a static library?</summary>

**A:** Both `pendu` and `pendu_tests` link the same compiled rules. The test binary has its own `main()` and never includes `main.cpp`.
</details>

## Try it yourself

1. **Show the word length choices.** Print how many words exist per length when `--length` has no match.
   <details><summary>Hint</summary>A <code>std::map&lt;std::size_t, int&gt;</code> filled from <code>list.words</code> in <code>main.cpp</code>.</details>
2. **Hint command.** Typing `?` reveals one hidden letter and costs a life.
   <details><summary>Hint</summary>Add <code>Game::hint()</code> in <code>game.cpp</code> and a unit test before touching <code>main.cpp</code>.</details>
3. **O(1) tried letters.** Replace `tried_.find` with a `std::bitset<26>`, keep `tried()` in play order.
   <details><summary>Hint</summary>Keep both: the bitset for lookups, the string for display. All tests should still pass.</details>
4. **Solver.** Write `best_guess(words, pattern, tried)` and let the computer play itself.
   <details><summary>Hint</summary>Filter by length and pattern (<code>_</code> matches any untried letter), then count each letter once per word.</details>
5. **Evil Hangman.** Make the computer dodge your guesses.
   <details><summary>Hint</summary>Group candidates by the positions of the guessed letter; the group key can be the masked string.</details>

## Go deeper

- Bjarne Stroustrup, *A Tour of C++* (3rd ed.): strings, containers, I/O streams, `<random>`.
- cppreference: [`std::getline`](https://en.cppreference.com/w/cpp/string/basic_string/getline), [`<random>`](https://en.cppreference.com/w/cpp/header/random), [`std::from_chars`](https://en.cppreference.com/w/cpp/utility/from_chars).
- Stephan T. Lavavej, "rand() Considered Harmful" (GoingNative 2013 talk): why `% n` and time seeds go wrong.
- Joel Spolsky, "The Absolute Minimum Every Software Developer Absolutely, Positively Must Know About Unicode and Character Sets" (2003).
- CMake docs: [Testing With CMake and CTest](https://cmake.org/cmake/help/book/mastering-cmake/chapter/Testing%20With%20CMake%20and%20CTest.html).
- Keith Schwarz, "Evil Hangman", Stanford Nifty Assignments (2011).
