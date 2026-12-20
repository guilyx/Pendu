// The rules of Hangman, with no input or output: a Game only knows the
// secret word and the letters tried so far. main.cpp does all the talking.
#ifndef PENDU_GAME_HPP
#define PENDU_GAME_HPP

#include <cstddef>
#include <string>

namespace pendu {

enum class Verdict {
    Hit,           // the letter is in the word
    Miss,          // it is not: one life lost
    AlreadyTried,  // tried before: nothing changes, no life lost
    Invalid,       // not a lowercase ASCII letter
    GameOver,      // the game already ended
};

struct GuessResult {
    Verdict verdict;
    int occurrences;  // how many times the letter appears (0 unless Hit)
};

class Game {
public:
    static constexpr int kDefaultMaxMisses = 6;  // head, body, two arms, two legs

    // `secret` must be non-empty and lowercase a-z (see normalize_word).
    // Throws std::invalid_argument otherwise, or if max_misses < 1.
    explicit Game(std::string secret, int max_misses = kDefaultMaxMisses);

    GuessResult guess(char letter);

    const std::string& secret() const { return secret_; }
    const std::string& tried() const { return tried_; }  // in the order played
    std::string masked(char hidden = '_') const;          // "c__ff_e"

    int misses() const { return misses_; }
    int max_misses() const { return max_misses_; }
    int misses_left() const { return max_misses_ - misses_; }
    int turns() const { return turns_; }  // new letters played (repeats don't count)

    bool won() const { return found_ == secret_.size(); }
    bool lost() const { return misses_ >= max_misses_; }
    bool over() const { return won() || lost(); }

private:
    std::string secret_;
    std::string tried_;
    std::size_t found_ = 0;  // letters of the secret already revealed
    int max_misses_;
    int misses_ = 0;
    int turns_ = 0;
};

// ASCII-art gallows for `misses` out of `max_misses` (scaled to 6 stages).
std::string gallows(int misses, int max_misses);

}  // namespace pendu

#endif  // PENDU_GAME_HPP
