//
// Created by Harold on 2026/12/9.
//

#include <algorithm>
#include <deque>
#include <fstream>
#include <print>
#include <ranges>
#include <string>
#include <string_view>
#include <vector>

#include "../utils/mat.h"

using B = Mat<char>;

static constexpr std::string_view Shapes = "|-F7LJ";
// Shape  -> Up Down Left Right
// |         1  1    0    0
// -         0  0    1    1
// F         0  1    0    1
// 7         0  1    1    0
// L         1  0    0    1
// J         1  0    1    0

enum Dir: unsigned
{
    U = 1, D = 2, L = 4, R = 8
};

Dir dir(Point p)
{
    if (p.x == -1) return U;
    if (p.x == 1) return D;
    if (p.y == -1) return L;
    return R;
}

Dir opposite(Dir d)
{
    switch (d)
    {
        case U: return D;
        case D: return U;
        case L: return R;
        case R: return L;
    }
    return U;
}

unsigned connections(char tile)
{
    switch (tile)
    {
        case '|': return U | D;
        case '-': return L | R;
        case 'F': return R | D;
        case '7': return L | D;
        case 'L': return R | U;
        case 'J': return L | U;
        default: return 0u;
    }
}

size_t base_print_time(char tile)
{
    switch (tile)
    {
        case '|': return 2;
        case '-': return 3;
        case 'F': return 5;
        case '7': return 7;
        case 'L': return 11;
        case 'J': return 13;
        default: return 0;
    }
}

size_t part_1(char const* fn)
{
    std::ifstream ifs(fn);

    B board;
    read_all(ifs, board);

    int R = board.rows, C = board.cols;
    std::deque<Point> q;
    std::ranges::for_each(std::views::cartesian_product(std::views::iota(0, R), std::views::iota(0, C)), [&b = std::as_const(board), &q](auto p) { auto [i, j] = p; if (b[i, j] == '.') q.emplace_back(i, j); });

    // up, down, left, right
    constexpr int di[4] = {-1, 1, 0, 0};
    constexpr int dj[4] = {0, 0, -1, 1};
    constexpr Dir dirs[4] = {Dir::U, Dir::D, Dir::L, Dir::R};

    while (!q.empty())
    {
        auto p = q.front();
        q.pop_front();

        if (board[p] != '.') continue;

        unsigned must = 0;
        unsigned never = 0;
        for (auto k = 0; k < 4; k++)
        {
            Point n{p.x + di[k], p.y + dj[k]};
            auto d = dirs[k];

            if (!board.valid_pos(n))
            {
                never |= d;
                continue;
            }

            auto tile = board[n];
            if (tile == '#') never |= d;  // obstruction
            else if (tile == '.') continue;  // unknown yet
            else if (connections(tile) & opposite(d)) must |= d;  // neighbor points back
            else never |= d;  // neighbor points elsewhere
        }
        
        char deduced = '.';
        int candidates = 0;
        for (auto s : Shapes)
        {
            auto mask = connections(s);
            if ((mask & must) == must && (mask & never) == 0u)
            {
                deduced = s;
                candidates++;
            }
        }
        if (candidates != 1) continue;  // uncertain
        board[p] = deduced;

        for (auto k = 0; k < 4; k++)
        {
            Point n{p.x + di[k], p.y + dj[k]};
            if (board.valid_pos(n) && board[n] == '.') q.push_back(n);
        }
    }

    //std::println("{}", board);

    return *std::ranges::fold_left_first(std::views::cartesian_product(std::views::iota(0, R), std::views::iota(0, C)) | std::views::transform([&board](auto p) { auto [i, j] = p; return base_print_time(board[i, j]) * (1 + i + 1000 * j); }), std::plus{});
}



int main(int argc, char* argv[])
{
    std::println("How many microseconds would it take to print a partially-repaired mainboard with as many traces as you can deduce?\n{}", part_1(argv[1]));
}