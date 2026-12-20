#include "text.hpp"

#include <cstddef>

namespace pendu {
namespace {

bool is_ascii_letter(unsigned char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

char ascii_lower(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : static_cast<char>(c);
}

// Second byte of a UTF-8 sequence starting with 0xC3 (Latin-1 Supplement,
// U+00C0..U+00FF) -> folded ASCII. Only the letters French uses are mapped;
// anything else returns an empty view.
std::string_view fold_c3(unsigned char second) {
    switch (second) {
        case 0x80: case 0x82: case 0x84:  // À Â Ä
        case 0xA0: case 0xA2: case 0xA4:  // à â ä
            return "a";
        case 0x86: case 0xA6:  // Æ æ
            return "ae";
        case 0x87: case 0xA7:  // Ç ç
            return "c";
        case 0x88: case 0x89: case 0x8A: case 0x8B:  // È É Ê Ë
        case 0xA8: case 0xA9: case 0xAA: case 0xAB:  // è é ê ë
            return "e";
        case 0x8E: case 0x8F: case 0xAE: case 0xAF:  // Î Ï î ï
            return "i";
        case 0x94: case 0x96: case 0xB4: case 0xB6:  // Ô Ö ô ö
            return "o";
        case 0x99: case 0x9B: case 0x9C:  // Ù Û Ü
        case 0xB9: case 0xBB: case 0xBC:  // ù û ü
            return "u";
        case 0xBF:  // ÿ
            return "y";
        default:
            return {};
    }
}

bool is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

}  // namespace

std::optional<std::string> normalize_word(std::string_view word) {
    std::string out;
    out.reserve(word.size());
    for (std::size_t i = 0; i < word.size(); ++i) {
        const auto c = static_cast<unsigned char>(word[i]);
        if (is_ascii_letter(c)) {
            out += ascii_lower(c);
            continue;
        }
        if (c == 0xC3 && i + 1 < word.size()) {
            const std::string_view folded = fold_c3(static_cast<unsigned char>(word[i + 1]));
            if (folded.empty()) return std::nullopt;
            out += folded;
            ++i;
            continue;
        }
        if (c == 0xC5 && i + 1 < word.size()) {
            const auto next = static_cast<unsigned char>(word[i + 1]);
            if (next == 0x92 || next == 0x93) {  // Œ œ
                out += "oe";
                ++i;
                continue;
            }
            if (next == 0xB8) {  // Ÿ
                out += "y";
                ++i;
                continue;
            }
        }
        return std::nullopt;
    }
    if (out.empty()) return std::nullopt;
    return out;
}

std::optional<char> normalize_guess(std::string_view input) {
    std::size_t begin = 0;
    std::size_t end = input.size();
    while (begin < end && is_space(input[begin])) ++begin;
    while (end > begin && is_space(input[end - 1])) --end;

    const auto folded = normalize_word(input.substr(begin, end - begin));
    if (!folded || folded->size() != 1) return std::nullopt;
    return (*folded)[0];
}

}  // namespace pendu
