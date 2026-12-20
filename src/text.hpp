// Text helpers: turn what the player types (or what the word list holds)
// into plain lowercase ASCII letters, folding French accents (é -> e).
#ifndef PENDU_TEXT_HPP
#define PENDU_TEXT_HPP

#include <optional>
#include <string>
#include <string_view>

namespace pendu {

// Fold one word: ASCII letters are lowercased, UTF-8 French accented letters
// lose their accent (é è ê ë -> e, ç -> c, œ -> oe, æ -> ae).
// Returns nullopt if the word is empty or holds anything else
// (digits, hyphens, apostrophes, spaces, other scripts).
std::optional<std::string> normalize_word(std::string_view word);

// Fold one guess typed by the player. Surrounding whitespace is ignored.
// Returns the letter if the input is exactly one letter after folding
// ("E", "e", "é", " É " all give 'e'), nullopt otherwise ("", "ab", "3", "œ").
std::optional<char> normalize_guess(std::string_view input);

}  // namespace pendu

#endif  // PENDU_TEXT_HPP
