// Unit tests for the game logic, text folding and word loading.
// No framework: each CHECK prints the failing line, main() returns non-zero.
#include <iostream>
#include <random>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>

#include "game.hpp"
#include "text.hpp"
#include "words.hpp"

namespace {

int failures = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            ++failures;                                                          \
            std::cerr << __FILE__ << ":" << __LINE__ << ": CHECK(" #cond ")\n";  \
        }                                                                        \
    } while (0)

template <typename F>
bool throws_invalid(F&& f) {
    try {
        f();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

using pendu::Game;
using pendu::Verdict;

void test_hit_reveals_every_occurrence() {
    Game g("chiffre");
    const auto r = g.guess('f');
    CHECK(r.verdict == Verdict::Hit);
    CHECK(r.occurrences == 2);
    CHECK(g.masked() == "___ff__");
    CHECK(g.misses() == 0);
    CHECK(g.turns() == 1);
}

void test_miss_costs_a_life() {
    Game g("chat", 3);
    CHECK(g.guess('z').verdict == Verdict::Miss);
    CHECK(g.misses() == 1);
    CHECK(g.misses_left() == 2);
    CHECK(!g.over());
}

void test_repeat_is_free() {
    Game g("chat", 3);
    g.guess('z');
    g.guess('c');
    CHECK(g.guess('z').verdict == Verdict::AlreadyTried);
    CHECK(g.guess('c').verdict == Verdict::AlreadyTried);
    CHECK(g.misses() == 1);  // the repeated miss did not cost a second life
    CHECK(g.turns() == 2);   // and repeats are not counted as turns
    CHECK(g.tried() == "zc");
}

void test_invalid_letters_rejected() {
    Game g("chat");
    CHECK(g.guess('C').verdict == Verdict::Invalid);  // callers must normalize first
    CHECK(g.guess('3').verdict == Verdict::Invalid);
    CHECK(g.turns() == 0);
}

void test_win() {
    Game g("ete");
    g.guess('e');
    CHECK(!g.won());
    g.guess('t');
    CHECK(g.won());
    CHECK(g.over());
    CHECK(!g.lost());
    CHECK(g.guess('a').verdict == Verdict::GameOver);
}

void test_lose() {
    Game g("a", 2);
    g.guess('x');
    g.guess('y');
    CHECK(g.lost());
    CHECK(g.over());
    CHECK(g.guess('a').verdict == Verdict::GameOver);  // too late
}

void test_bad_secrets_rejected() {
    CHECK(throws_invalid([] { Game g(""); }));
    CHECK(throws_invalid([] { Game g("Chat"); }));
    CHECK(throws_invalid([] { Game g("c'est"); }));
    CHECK(throws_invalid([] { Game g("chat", 0); }));
}

void test_normalize_guess() {
    CHECK(pendu::normalize_guess("e") == 'e');
    CHECK(pendu::normalize_guess("E") == 'e');
    CHECK(pendu::normalize_guess(" e \r") == 'e');
    CHECK(pendu::normalize_guess("\xC3\xA9") == 'e');  // é
    CHECK(pendu::normalize_guess("\xC3\x89") == 'e');  // É
    CHECK(pendu::normalize_guess("\xC3\xA7") == 'c');  // ç
    CHECK(pendu::normalize_guess("\xC3\xAF") == 'i');  // ï
    CHECK(!pendu::normalize_guess(""));
    CHECK(!pendu::normalize_guess("   "));
    CHECK(!pendu::normalize_guess("ab"));
    CHECK(!pendu::normalize_guess("3"));
    CHECK(!pendu::normalize_guess("-"));
    CHECK(!pendu::normalize_guess("\xC5\x93"));  // œ folds to two letters
    CHECK(!pendu::normalize_guess("\xC3"));      // truncated UTF-8
}

void test_normalize_word() {
    CHECK(pendu::normalize_word("Chimère") == std::string("chimere"));
    CHECK(pendu::normalize_word("c\xC5\x93ur") == std::string("coeur"));  // cœur
    CHECK(pendu::normalize_word("\xC3\x87\x61") == std::string("ca"));     // Ça
    CHECK(!pendu::normalize_word("aujourd'hui"));
    CHECK(!pendu::normalize_word("peut-etre"));
    CHECK(!pendu::normalize_word("deux mots"));
    CHECK(!pendu::normalize_word(""));
}

void test_load_words() {
    std::istringstream in("chat\r\n  Chien  \n\n\xC3\xA9t\xC3\xA9\npeut-etre\n42\nzebre");
    const auto list = pendu::load_words(in);
    CHECK((list.words == std::vector<std::string>{"chat", "chien", "ete", "zebre"}));
    CHECK(list.skipped == 2);
    CHECK((pendu::words_of_length(list.words, 5) == std::vector<std::string>{"chien", "zebre"}));
    CHECK(pendu::words_of_length(list.words, 30).empty());
}

void test_pick_word() {
    const std::vector<std::string> words{"un", "deux", "trois"};
    std::mt19937 a(42), b(42);
    CHECK(pendu::pick_word(words, a) == pendu::pick_word(words, b));  // same seed, same word

    std::set<std::string> seen;
    std::mt19937 rng(7);
    for (int i = 0; i < 200; ++i) seen.insert(pendu::pick_word(words, rng));
    CHECK(seen.size() == words.size());  // every word can come up

    CHECK(throws_invalid([&] { pendu::pick_word({}, rng); }));
}

void test_gallows_stages() {
    CHECK(pendu::gallows(0, 6).find('O') == std::string::npos);
    CHECK(pendu::gallows(1, 6).find('O') != std::string::npos);
    CHECK(pendu::gallows(6, 6) == pendu::gallows(3, 3));  // scaled to 6 stages
}

}  // namespace

int main() {
    test_hit_reveals_every_occurrence();
    test_miss_costs_a_life();
    test_repeat_is_free();
    test_invalid_letters_rejected();
    test_win();
    test_lose();
    test_bad_secrets_rejected();
    test_normalize_guess();
    test_normalize_word();
    test_load_words();
    test_pick_word();
    test_gallows_stages();

    if (failures) {
        std::cerr << failures << " check(s) failed\n";
        return 1;
    }
    std::cout << "all tests passed\n";
    return 0;
}
