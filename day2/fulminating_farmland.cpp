//
// Created by Harold on 2026/12/2.
//

#include <algorithm>
#include <fstream>
#include <print>
#include <ranges>
#include <string_view>
#include <unordered_map>

constexpr std::string_view way_points = "roygbv";

int part_1(char const* fn)
{
    std::ifstream ifs(fn);
    char s = 'r';
    int cnt = 0;
    std::ranges::for_each(std::views::istream<char>(ifs), [&s, &cnt](char w) { cnt += s == w ? 6 : (way_points.find(w) + 6 - way_points.find(s)) % 6; s = w; });
    return cnt;
}

constexpr std::string_view order = "rvbgyo";

int part_2(char const* fn)
{
    std::ifstream ifs(fn);
    std::unordered_map<char, int> pc;
    std::ranges::for_each(std::views::istream<char>(ifs), [&pc](char w) { pc[w]++; });
    char s = 'r';
    int cnt = 0;
    while (!pc.empty())
    {
        if (pc.contains(s))
        {
            cnt += 6 * pc[s];
            pc.erase(s);
        }
        else
        {
            char w = order[(order.find(s) + 1) % 6];
            cnt += (way_points.find(w) + 6 - way_points.find(s)) % 6;
            s = w;
            pc[s]--;
        }
    }
    
    return cnt;
}

int main(int argc, char* argv[])
{
    std::println("Starting at a red waypoint, what distance would the program cause the robot to travel?\n{}", part_1(argv[1]));
    std::println("Starting at a red waypoint, what distance would the rearranged program cause the robot to travel?\n{}", part_2(argv[1]));
    return 0;
}