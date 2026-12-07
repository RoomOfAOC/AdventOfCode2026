//
// Created by Harold on 2026/12/7.
//

#include <algorithm>
#include <fstream>
#include <functional>
#include <print>
#include <ranges>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../utils/str_op.h"

auto A = [](auto cur, auto a) -> decltype(cur)
{
    return cur == 0 ? a : cur * 10 + a;
};

auto A_star = [](auto cur, auto a) -> decltype(cur)
{
    return cur * a;
};

auto A_slash = [](auto cur, auto a) -> decltype(cur)
{
    return cur / a;
};

auto A_B = [](auto cur, auto a, auto b) -> decltype(cur)
{
    auto cur_s = std::to_string(cur);
    std::replace(cur_s.begin(), cur_s.end(), static_cast<char>('0' + a), static_cast<char>('0' + b));
    return parse_num<decltype(cur)>(cur_s);
};

auto oct = [](auto cur) -> decltype(cur)
{
    std::stringstream ss;
    ss << std::oct << cur;
    return parse_num<decltype(cur)>(ss.str());
};

auto bksp = [](auto cur) -> decltype(cur)
{
    auto cur_s = std::to_string(cur);
    cur_s.pop_back();
    return cur_s.empty() ? 0 : parse_num<decltype(cur)>(cur_s);
};

static std::regex const button_re(R"(\[([^\]]+)\])");
static std::regex const replace_re(R"((\d)->(\d))");
static std::regex const multiply_re(R"(\*(\d+))");
static std::regex const divide_re(R"(/(\d+))");
static std::regex const append_re(R"((\d+))");

int part_1(char const* fn)
{
    std::ifstream ifs(fn);

    std::string line;
    std::getline(ifs, line);

    std::vector<std::function<int(int)>> buttons;
    std::smatch match;
    for (auto it = std::sregex_iterator(line.begin(), line.end(), button_re); it != std::sregex_iterator(); ++it)
    {
        auto const token = (*it)[1].str();
        if (token == "oct")
            buttons.push_back(oct);
        else if (token == "bksp")
            buttons.push_back(bksp);
        else if (std::regex_match(token, match, replace_re))
        {
            auto a = parse_num<int>(match[1].str());
            auto b = parse_num<int>(match[2].str());
            buttons.push_back([a, b](int cur) { return A_B(cur, a, b); });
        }
        else if (std::regex_match(token, match, multiply_re))
        {
            auto a = parse_num<int>(match[1].str());
            buttons.push_back([a](int cur) { return A_star(cur, a); });
        }
        else if (std::regex_match(token, match, divide_re))
        {
            auto a = parse_num<int>(match[1].str());
            buttons.push_back([a](int cur) { return A_slash(cur, a); });
        }
        else if (std::regex_match(token, match, append_re))
        {
            auto a = parse_num<int>(match[1].str());
            buttons.push_back([a](int cur) { return A(cur, a); });
        }
    }

    std::set<int> reachable{0};
    std::set<int> current{0};
    for (auto press = 0; press < 3; press++)
    {
        std::set<int> next;
        for (auto value : current)
            for (auto const& button : buttons)
                next.insert(button(value));
        reachable.insert(next.begin(), next.end());
        current = std::move(next);
    }

    return std::ranges::fold_left(reachable, 0, std::plus{});
}

long part_2(char const* fn)
{
    std::ifstream ifs(fn);

    std::string line;
    std::getline(ifs, line);

    std::vector<std::function<long(long)>> buttons;
    std::smatch match;
    for (auto it = std::sregex_iterator(line.begin(), line.end(), button_re); it != std::sregex_iterator(); ++it)
    {
        auto const token = (*it)[1].str();
        if (token == "oct")
            buttons.push_back(oct);
        else if (token == "bksp")
            buttons.push_back(bksp);
        else if (std::regex_match(token, match, replace_re))
        {
            auto a = parse_num<long>(match[1].str());
            auto b = parse_num<long>(match[2].str());
            buttons.push_back([a, b](long cur) { return A_B(cur, a, b); });
        }
        else if (std::regex_match(token, match, multiply_re))
        {
            auto a = parse_num<long>(match[1].str());
            buttons.push_back([a](long cur) { return A_star(cur, a); });
        }
        else if (std::regex_match(token, match, divide_re))
        {
            auto a = parse_num<long>(match[1].str());
            buttons.push_back([a](long cur) { return A_slash(cur, a); });
        }
        else if (std::regex_match(token, match, append_re))
        {
            auto a = parse_num<long>(match[1].str());
            buttons.push_back([a](long cur) { return A(cur, a); });
        }
    }

    std::set<long> reachable{0};
    std::vector<long> current{0};
    while (!current.empty())
    {
        std::vector<long> next;
        for (auto value : current)
            for (auto const& button : buttons)
            {
                auto result = button(value);
                // a button that would exceed four digits does nothing
                if (result <= 9999 && reachable.insert(result).second) next.push_back(result);
            }
        current = std::move(next);
    }

    return std::ranges::fold_left(reachable, 0L, std::plus<long>{});
}


int main(int argc, char* argv[])
{
    std::println("What is the sum of every number reachable in at most three button presses?\n{}", part_1(argv[1]));
    std::println("What is the sum of every number reachable in any number of button presses?\n{}", part_2(argv[1]));
}