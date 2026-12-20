// Loading the word list and picking a secret word.
#ifndef PENDU_WORDS_HPP
#define PENDU_WORDS_HPP

#include <cstddef>
#include <istream>
#include <random>
#include <string>
#include <vector>

namespace pendu {

struct WordList {
    std::vector<std::string> words;  // normalized: lowercase a-z only
    std::size_t skipped = 0;         // non-empty lines that were not a single word
};

// One word per line. Handles Windows line endings, surrounding spaces and
// accented letters (folded); skips blank lines and anything that isn't a word.
WordList load_words(std::istream& in);

// Words with exactly `length` letters.
std::vector<std::string> words_of_length(const std::vector<std::string>& words, std::size_t length);

// Uniform pick. Throws std::invalid_argument if `candidates` is empty.
const std::string& pick_word(const std::vector<std::string>& candidates, std::mt19937& rng);

}  // namespace pendu

#endif  // PENDU_WORDS_HPP
