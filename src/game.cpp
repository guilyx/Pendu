#include "game.hpp"

#include <algorithm>
#include <stdexcept>

namespace pendu {
namespace {

bool is_lower_letter(char c) { return c >= 'a' && c <= 'z'; }

}  // namespace

Game::Game(std::string secret, int max_misses)
    : secret_(std::move(secret)), max_misses_(max_misses) {
    if (secret_.empty()) throw std::invalid_argument("secret word is empty");
    if (!std::all_of(secret_.begin(), secret_.end(), is_lower_letter))
        throw std::invalid_argument("secret word must be lowercase a-z: " + secret_);
    if (max_misses_ < 1) throw std::invalid_argument("max_misses must be at least 1");
}

GuessResult Game::guess(char letter) {
    if (over()) return {Verdict::GameOver, 0};
    if (!is_lower_letter(letter)) return {Verdict::Invalid, 0};
    if (tried_.find(letter) != std::string::npos) return {Verdict::AlreadyTried, 0};

    tried_ += letter;
    ++turns_;
    const auto hits = static_cast<int>(std::count(secret_.begin(), secret_.end(), letter));
    if (hits == 0) {
        ++misses_;
        return {Verdict::Miss, 0};
    }
    found_ += static_cast<std::size_t>(hits);
    return {Verdict::Hit, hits};
}

std::string Game::masked(char hidden) const {
    std::string out = secret_;
    for (char& c : out)
        if (tried_.find(c) == std::string::npos) c = hidden;
    return out;
}

std::string gallows(int misses, int max_misses) {
    // Scale any number of lives onto the 6 body parts.
    const int stage = max_misses <= 0 ? 6 : std::clamp(misses * 6 / max_misses, 0, 6);
    const char* head = stage >= 1 ? "O" : " ";
    const char* left_arm = stage >= 3 ? "/" : " ";
    const char* body = stage >= 2 ? "|" : " ";
    const char* right_arm = stage >= 4 ? "\\" : " ";
    const char* left_leg = stage >= 5 ? "/" : " ";
    const char* right_leg = stage >= 6 ? "\\" : " ";

    std::string out;
    out += "  +---+\n";
    out += "  |   |\n";
    out += "  |   " + std::string(head) + "\n";
    out += "  |  " + std::string(left_arm) + body + right_arm + "\n";
    out += "  |  " + std::string(left_leg) + " " + right_leg + "\n";
    out += "  |\n";
    out += "=====\n";
    return out;
}

}  // namespace pendu
