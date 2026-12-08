//
// Created by Harold on 2026/12/8.
//

#include <algorithm>
#include <fstream>
#include <print>
#include <string>
#include <string_view>
#include <vector>

#include "../utils/str_op.h"

struct Params
{
    std::string seed;
    int start{};
    int length{};
};

Params parse_params(char const* fn)
{
    std::ifstream ifs(fn);

    Params p;
    std::string line;
    while (std::getline(ifs, line))
    {
        auto const kv = split(line, ": ");

        if (kv[0] == "Seed") p.seed = std::string(kv[1]);
        else if (kv[0] == "Password start") p.start = parse_num<int>(kv[1]);
        else if (kv[0] == "Password length") p.length = parse_num<int>(kv[1]);
    }

    return p;
}

std::string extend(std::string s, size_t need)
{
    // for (size_t n = 1; s.size() < need; ++n)
    //     s += std::views::counted(s.begin() + n - 1, n) | std::views::reverse | std::ranges::to<std::string>();
    // return s;

    // ;)
    return std::ranges::for_each(std::views::iota(size_t{1}) | std::views::take_while([&s, need](size_t n) { return s.size() < need ? s += std::views::counted(s.begin() + n - 1, n) | std::views::reverse | std::ranges::to<std::string>(), true : false; }), [](auto){}), s;
}

std::string part_1(char const* fn)
{
    auto const p = parse_params(fn);
    auto const need = static_cast<size_t>(p.start + p.length - 1);
    auto const s = extend(p.seed, need);
    return s.substr(p.start - 1, p.length);
}

// after n steps
std::vector<size_t> n_steps(size_t seed_len, size_t need)
{
    std::vector<size_t> seq_lengths{seed_len};
    for (size_t n = 1; seq_lengths.back() < need; ++n) seq_lengths.push_back(seq_lengths.back() + n);
    return seq_lengths;
}

// 2 * (n - 1) - i
char char_at(size_t pos, std::string const& seed, std::vector<size_t> const& seq_lengths)
{
    auto const seed_len = seed.size();

    while (pos >= seed_len)
    {
        auto const step = std::ranges::distance(seq_lengths.begin(), std::ranges::upper_bound(seq_lengths, pos));
        auto const i = pos - seq_lengths[step - 1];
        pos = 2 * (step - 1) - i;
    }
    return seed[pos];
}

std::string password(Params const& p, size_t start)
{
    size_t const end = start + p.length - 1;
    auto const seq_lengths = n_steps(p.seed.size(), end);

    std::string out; out.reserve(p.length);
    for (auto pos = start - 1; pos < end; pos++) out += char_at(pos, p.seed, seq_lengths);
    return out;
}

std::string part_2(char const* fn)
{
    auto const p = parse_params(fn);
    return password(p, static_cast<size_t>(p.start) + 100000000000000);
}


int main(int argc, char* argv[])
{
    std::println("What is the password?\n{}", part_1(argv[1]));
    std::println("What is the new password?\n{}", part_2(argv[1]));
}