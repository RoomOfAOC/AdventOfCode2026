//
// Created by Harold on 2026/12/11.
//

#include <algorithm>
#include <fstream>
#include <print>
#include <ranges>
#include <regex>
#include <utility>
#include <vector>

#include "../utils/str_op.h"

static std::regex const instruction_pattern(R"(^acc = (?:acc \+ (-?\d+)|(-?\d+) - acc)(?: if acc (<|>) (-?\d+))?\s*$)");

long long part_1(char const* fn)
{
    long long acc = 2026;
    auto accumulate = [&acc](std::string const& instruction)
    {
        std::smatch m;
        std::regex_match(instruction, m, instruction_pattern);

        auto acc_n = m[1].matched ? acc + parse_num<long long>(m[1].str())
                                  : parse_num<long long>(m[2].str()) - acc;
        if (!m[4].matched) acc = acc_n;
        else
        {
            auto cmp = m[3].str();
            auto y = parse_num<long long>(m[4].str());
            if (cmp == ">" && acc > y) acc = acc_n;
            else if (cmp == "<" && acc < y) acc = acc_n;
        }
    };

    std::ifstream ifs(fn);
    std::string line;

    while (std::getline(ifs, line) && !line.empty()) accumulate(line);
    return acc;
}

long long part_2(char const* fn)
{
    std::ifstream ifs(fn);
    std::string line;
    std::vector<std::string> instructions;

    while (std::getline(ifs, line) && !line.empty()) instructions.push_back(line);

    // location IDs can reach item number 2026 as disjoint inclusive ranges
    using Range = std::pair<long long, long long>;
    std::vector<Range> candidates{{2026ll, 2026ll}};

    // a condition will cut a range of location IDs in two
    auto clip = [](Range range, std::string const& cmp, long long bound, bool keep_holds)
    {
        auto holds = cmp == ">" ? Range{std::max(range.first, bound + 1), range.second}
                                : Range{range.first, std::min(range.second, bound - 1)};
        auto fails = cmp == ">" ? Range{range.first, std::min(range.second, bound)}
                                : Range{std::max(range.first, bound), range.second};
        return keep_holds ? holds : fails;
    };

    for (auto const& instruction : instructions | std::views::reverse)
    {
        std::smatch m;
        std::regex_match(instruction, m, instruction_pattern);

        auto plus = m[1].matched;
        auto value = parse_num<long long>(plus ? m[1].str() : m[2].str());
        auto has_condition = m[4].matched;
        auto cmp = has_condition ? m[3].str() : std::string{};
        auto bound = has_condition ? parse_num<long long>(m[4].str()) : 0ll;

        std::vector<Range> next; next.reserve(candidates.size() * 2);

        for (auto const& range : candidates)
        {
            // location IDs whose item number the assignment could have produced
            auto assigned = plus ? Range{range.first - value, range.second - value}
                                 : Range{value - range.second, value - range.first};

            if (!has_condition)
            {
                next.push_back(assigned);
                continue;
            }

            if (auto kept = clip(assigned, cmp, bound, true); kept.first <= kept.second) next.push_back(kept);
            if (auto kept = clip(range, cmp, bound, false); kept.first <= kept.second) next.push_back(kept);
        }

        std::sort(next.begin(), next.end());
        candidates.clear();
        for (auto const& range : next)
        {
            if (!candidates.empty() && range.first <= candidates.back().second + 1)
                candidates.back().second = std::max(candidates.back().second, range.second);
            else candidates.push_back(range);
        }
    }

    return *std::ranges::fold_left_first(candidates | std::views::transform([](auto const& r) { return r.second - r.first + 1; }), std::plus{});
}

int main(int argc, char* argv[])
{
    std::println("What location ID does the logistics software report for item number 2026?\n{}", part_1(argv[1]));
    std::println("How many location IDs produce item number 2026?\n{}", part_2(argv[1]));
}