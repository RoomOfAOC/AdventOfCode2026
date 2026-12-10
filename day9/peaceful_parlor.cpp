//
// Created by Harold on 2026/12/9.
//

#include <algorithm>
#include <bit>
#include <deque>
#include <fstream>
#include <optional>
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


// up, down, left, right
constexpr int di[4] = {-1, 1, 0, 0};
constexpr int dj[4] = {0, 0, -1, 1};
constexpr Dir dirs[4] = {Dir::U, Dir::D, Dir::L, Dir::R};

// potential shapes mask of a damaged trace
unsigned candidates(B const& board, Point p)
{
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

    // whether shape Shapes[i] is possible
    unsigned mask = 0;
    for (auto i = 0u; i < Shapes.size(); i++)
    {
        auto conn = connections(Shapes[i]);
        if ((conn & must) == must && (conn & never) == 0u) mask |= 1u << i;
    }
    return mask;
}

// deduce every damaged trace with only one shape must be
bool deduce(B& board)
{
    int R = board.rows, C = board.cols;
    std::deque<Point> q;
    std::ranges::for_each(std::views::cartesian_product(std::views::iota(0, R), std::views::iota(0, C)), [&b = std::as_const(board), &q](auto p) { auto [i, j] = p; if (b[i, j] == '.') q.emplace_back(i, j); });

    while (!q.empty())
    {
        auto p = q.front();
        q.pop_front();

        if (board[p] != '.') continue;

        auto mask = candidates(board, p);
        if (mask == 0) return false;  // no shape can
        if (mask & (mask - 1)) continue;  // uncertain

        board[p] = Shapes[std::countr_zero(mask)];

        for (auto k = 0; k < 4; k++)
        {
            Point n{p.x + di[k], p.y + dj[k]};
            if (board.valid_pos(n) && board[n] == '.') q.push_back(n);
        }
    }
    return true;
}

// all traces in closed loop
bool connected(B const& board)
{
    int R = board.rows, C = board.cols;

    int total = 0;
    Point start{-1, -1};
    for (auto i = 0; i < R; i++)
        for (auto j = 0; j < C; j++)
            if (board[i, j] != '#')
            {
                total++;
                if (start.x < 0) start = Point{i, j};
            }

    auto shapes_mask_at = [&board](Point p) -> unsigned {
        if (board[p] == '.') return candidates(board, p);
        auto idx = Shapes.find(board[p]);
        return idx == std::string_view::npos ? 0u : 1u << idx;
    };

    B seen(R, C, 0);
    std::deque<Point> q{start};
    seen[start] = 1;
    int visited = 1;

    while (!q.empty())
    {
        auto p = q.front();
        q.pop_front();

        auto mask = shapes_mask_at(p);
        for (auto k = 0; k < 4; k++)
        {
            Point n{p.x + di[k], p.y + dj[k]};
            if (!board.valid_pos(n) || board[n] == '#' || seen[n]) continue;

            bool possible = false;
            for (auto i = 0u; i < Shapes.size() && !possible; i++)
                possible = ((mask >> i) & 1) && (connections(Shapes[i]) & dirs[k]);
            if (!possible) continue;

            seen[n] = 1;
            visited++;
            q.push_back(n);
        }
    }

    //std::println("{}", seen);

    return visited == total;
}

size_t print_time(B const& board)
{
    int R = board.rows, C = board.cols;
    return *std::ranges::fold_left_first(std::views::cartesian_product(std::views::iota(0, R), std::views::iota(0, C)) | std::views::transform([&board](auto p) { auto [i, j] = p; return base_print_time(board[i, j]) * (1 + i + 1000 * j); }), std::plus{});
}

size_t part_1(char const* fn)
{
    std::ifstream ifs(fn);

    B board;
    read_all(ifs, board);

    deduce(board);

    return print_time(board);
}


std::optional<size_t> repair(B board)
{
    if (!deduce(board)) return {};
    if (!connected(board)) return {};

    int R = board.rows, C = board.cols;

    Point best{-1, -1};
    unsigned best_mask = 0;  // less possible shapes
    for (auto i = 0; i < R; i++)
        for (auto j = 0; j < C; j++)
        {
            if (board[i, j] != '.') continue;

            auto mask = candidates(board, {i, j});
            if (best.x < 0 || std::popcount(mask) < std::popcount(best_mask))
            {
                best = Point{i, j};
                best_mask = mask;
            }
        }

    // all repaired
    if (best.x < 0) return print_time(board);

    for (auto i = 0u; i < Shapes.size(); i++)
    {
        if (!((best_mask >> i) & 1)) continue;

        B next = board;
        next[best] = Shapes[i];
        if (auto result = repair(next)) return result;
    }
    return {};
}

size_t part_2(char const* fn)
{
    std::ifstream ifs(fn);

    B board;
    read_all(ifs, board);

    return repair(board).value_or(0);
}

int main(int argc, char* argv[])
{
    std::println("How many microseconds would it take to print a partially-repaired mainboard with as many traces as you can deduce?\n{}", part_1(argv[1]));
    std::println("How many microseconds would it take to print\n{}", part_2(argv[1]));
}
