#include "words.hpp"

#include <stdexcept>

#include "text.hpp"

namespace pendu {

WordList load_words(std::istream& in) {
    WordList list;
    std::string line;
    while (std::getline(in, line)) {
        // Trim spaces and a trailing '\r' (files saved on Windows).
        const auto first = line.find_first_not_of(" \t\r");
        if (first == std::string::npos) continue;
        const auto last = line.find_last_not_of(" \t\r");
        const auto word = normalize_word(std::string_view(line).substr(first, last - first + 1));
        if (word) {
            list.words.push_back(*word);
        } else {
            ++list.skipped;
        }
    }
    return list;
}

std::vector<std::string> words_of_length(const std::vector<std::string>& words, std::size_t length) {
    std::vector<std::string> out;
    for (const auto& w : words)
        if (w.size() == length) out.push_back(w);
    return out;
}

const std::string& pick_word(const std::vector<std::string>& candidates, std::mt19937& rng) {
    if (candidates.empty()) throw std::invalid_argument("no word to pick from");
    std::uniform_int_distribution<std::size_t> dist(0, candidates.size() - 1);
    return candidates[dist(rng)];
}

}  // namespace pendu
