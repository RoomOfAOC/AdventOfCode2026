//
// Created by Harold on 2026/12/4.
//

#include <algorithm>
#include <fstream>
#include <print>
#include <ranges>
#include <regex>
#include <string>
#include <vector>

int part_1(char const* fn)
{
    std::ifstream ifs(fn);

    std::regex periodic_pattern(R"(^\?*(.)?\?*(?:\1\?*)*$)");

    int cnt = 0;
    std::string line;

    while (std::getline(ifs, line))
    {
        // for (auto p : std::views::iota(size_t{1}, line.size() + 1))
        // {
        //     auto matched = true;
        //     for (auto r : std::views::iota(size_t{0}, p))
        //     {
        //         auto sequence = std::views::iota(r, line.size()) | std::views::stride(p) | std::views::transform([&line](size_t i) { return line[i]; }) | std::ranges::to<std::string>();
        //         matched = std::regex_match(sequence, periodic_pattern);
        //         if (!matched) break;
        //     }
        //     if (matched)
        //     {
        //         cnt += p;
        //         break;
        //     }
        // }

        // equal to the above but in one line ;)
        cnt += (std::views::iota(size_t{1}, line.size() + 1)
          | std::views::drop_while([&periodic_pattern, &line](size_t p) {
                return !std::ranges::all_of(std::views::iota(size_t{0}, p), [&periodic_pattern, &line, p](size_t r) {
                    return std::regex_match(std::views::iota(r, line.size()) | std::views::stride(p)
                        | std::views::transform([&line](size_t i) { return line[i]; })
                        | std::ranges::to<std::string>(), periodic_pattern);
                });
            })
          | std::views::take(1)
          | std::ranges::to<std::vector>())
          .front();
    }

    return cnt;
}

int part_2(char const* fn)
{
    std::ifstream ifs(fn);

    std::string line;
    std::string barcode;

    while (std::getline(ifs, line))
        barcode += line;

    std::string sequence(barcode.size(), '?');
    // std::regex_match throws regex_error(error_complexity)
    return (std::views::iota(size_t{1}, barcode.size() + 1)
          | std::views::drop_while([&barcode, &sequence](size_t p) {
                sequence.assign(p, '?');
                return !std::ranges::all_of(std::views::iota(size_t{0}, barcode.size()), [&barcode, &sequence, p](size_t i) {
                    if (barcode[i] == '?') return true;
                    if (sequence[i % p] == '?') return sequence[i % p] = barcode[i], true;
                    return sequence[i % p] == barcode[i];
                });
            })
          | std::views::take(1)
          | std::ranges::to<std::vector>())
          .front();
}


int main(int argc, char* argv[])
{
    std::println("What is the total number of required instructions?\n{}", part_1(argv[1]));
    std::println("What is the fewest number of instructions required to reprint the single giant barcode?\n{}", part_2(argv[1]));
}