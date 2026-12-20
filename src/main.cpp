// Terminal front end: reads options and guesses, prints the board.
// All the rules live in game.cpp; this file only talks to the player.
#include <charconv>
#include <fstream>
#include <iostream>
#include <random>
#include <string>
#include <string_view>

#include "game.hpp"
#include "text.hpp"
#include "words.hpp"

#ifndef PENDU_DEFAULT_WORDS
#define PENDU_DEFAULT_WORDS "data/liste_francais.txt"
#endif

namespace {

struct Options {
    std::string words_path = PENDU_DEFAULT_WORDS;
    std::size_t length = 0;  // 0 = any length
    int lives = pendu::Game::kDefaultMaxMisses;
    bool seeded = false;
    unsigned seed = 0;
};

void usage(std::ostream& out) {
    out << "Usage: pendu [--words FILE] [--length N] [--lives N] [--seed N]\n"
           "  --words FILE  word list, one word per line (default: " PENDU_DEFAULT_WORDS ")\n"
           "  --length N    only pick words with N letters\n"
           "  --lives N     wrong guesses allowed (default: 6)\n"
           "  --seed N      fixed random seed, for a repeatable game\n";
}

template <typename Int>
bool parse_int(std::string_view text, Int& out) {
    const auto* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, out);
    return ec == std::errc() && ptr == end;
}

// Returns false (after printing why) if the arguments are unusable.
bool parse_args(int argc, char** argv, Options& opt, bool& help) {
    for (int i = 1; i < argc; ++i) {
        const std::string_view arg = argv[i];
        if (arg == "-h" || arg == "--help") {
            help = true;
            return true;
        }
        if (i + 1 >= argc) {
            std::cerr << "pendu: missing value after " << arg << "\n";
            return false;
        }
        const std::string_view value = argv[++i];
        bool ok = true;
        if (arg == "--words") {
            opt.words_path = std::string(value);
        } else if (arg == "--length") {
            ok = parse_int(value, opt.length) && opt.length > 0;
        } else if (arg == "--lives") {
            ok = parse_int(value, opt.lives) && opt.lives > 0;
        } else if (arg == "--seed") {
            ok = parse_int(value, opt.seed);
            opt.seeded = true;
        } else {
            std::cerr << "pendu: unknown option " << arg << "\n";
            return false;
        }
        if (!ok) {
            std::cerr << "pendu: bad value for " << arg << ": " << value << "\n";
            return false;
        }
    }
    return true;
}

std::string spaced(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (i) out += ' ';
        out += s[i];
    }
    return out;
}

void show(const pendu::Game& game) {
    std::cout << pendu::gallows(game.misses(), game.max_misses()) << "\n"
              << "  Mot : " << spaced(game.masked()) << "\n"
              << "  Essais restants : " << game.misses_left();
    if (!game.tried().empty()) std::cout << "   Lettres jouées : " << spaced(game.tried());
    std::cout << "\n\n";
}

}  // namespace

int main(int argc, char** argv) {
    Options opt;
    bool help = false;
    if (!parse_args(argc, argv, opt, help)) {
        usage(std::cerr);
        return 64;
    }
    if (help) {
        usage(std::cout);
        return 0;
    }

    std::ifstream file(opt.words_path);
    if (!file) {
        std::cerr << "pendu: cannot open word list " << opt.words_path << "\n";
        return 66;
    }
    const pendu::WordList list = pendu::load_words(file);
    const auto candidates = opt.length ? pendu::words_of_length(list.words, opt.length) : list.words;
    if (candidates.empty()) {
        std::cerr << "pendu: no usable word";
        if (opt.length) std::cerr << " of " << opt.length << " letters";
        std::cerr << " in " << opt.words_path << "\n";
        return 65;
    }

    // std::random_device gives a real random seed; --seed makes a game repeatable.
    std::mt19937 rng(opt.seeded ? opt.seed : std::random_device{}());
    pendu::Game game(pendu::pick_word(candidates, rng), opt.lives);

    std::cout << "Le Pendu : trouve le mot de " << game.secret().size() << " lettres.\n\n";
    show(game);

    std::string line;
    while (!game.over()) {
        std::cout << "Lettre ? " << std::flush;
        if (!std::getline(std::cin, line)) {
            std::cout << "\nPartie abandonnée. Le mot était : " << game.secret() << "\n";
            return 1;
        }
        const auto letter = pendu::normalize_guess(line);
        if (!letter) {
            std::cout << "  Tape une seule lettre (les accents comptent comme la lettre simple).\n\n";
            continue;
        }
        const auto result = game.guess(*letter);
        switch (result.verdict) {
            case pendu::Verdict::Hit:
                std::cout << "  Oui ! '" << *letter << "' apparaît " << result.occurrences << " fois.\n\n";
                break;
            case pendu::Verdict::Miss:
                std::cout << "  Non, pas de '" << *letter << "'.\n\n";
                break;
            case pendu::Verdict::AlreadyTried:
                std::cout << "  '" << *letter << "' est déjà jouée.\n\n";
                continue;
            case pendu::Verdict::Invalid:
            case pendu::Verdict::GameOver:
                continue;
        }
        show(game);
    }

    if (game.won()) {
        std::cout << "Gagné en " << game.turns() << " coups ! Le mot était : " << game.secret() << "\n";
        return 0;
    }
    std::cout << "Perdu ! Le mot était : " << game.secret() << "\n";
    return 0;
}
