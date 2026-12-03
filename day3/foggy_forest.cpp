//
// Created by Harold on 2026/12/3.
//

#include <algorithm>
#include <fstream>
#include <print>
#include <string_view>
#include <vector>
#include <unordered_set>

#include "../utils/mat.h"

int part_1(char const* fn)
{
    std::ifstream ifs(fn);
    Mat<char> m;
    read_all(ifs, m);

    int cnt = 0;
    std::vector<bool> two_ending_trees(m.cols, false);

    for (auto r1 = 0; r1 < m.rows; r1++)
        for (auto r2 = r1 + 1; r2 < m.rows; r2++)
        {
            for (auto c = 0; c < m.cols; c++)
                two_ending_trees[c] = (m[r1, c] == '#' && m[r2, c] == '#');

            auto const d = r2 - r1;
            for (auto c = 0; c + d < m.cols; c++)
                if (two_ending_trees[c] && two_ending_trees[c + d])
                    cnt++;
        }
    return cnt;
}

int part_2(char const* fn)
{
    std::ifstream ifs(fn);
    Mat<char> m;
    read_all(ifs, m);

    std::unordered_set<Point> trees;
    for (int r = 0; r < m.rows; r++)
        for (int c = 0; c < m.cols; c++)
            if (m[r, c] == '#')
                trees.emplace(r, c);

    auto is_tree = [R = m.rows, C = m.cols, &trees](int const r, int const c) {
        return 0 <= r && r < R && 0 <= c && c < C && trees.contains(Point{r, c});
    };
    int cnt = 0;
    for (auto p = trees.cbegin(); p != trees.cend(); p++)
        for (auto q = std::next(p); q != trees.cend(); q++)
        {
            auto const dr = q->x - p->x, dc = q->y - p->y;
            if (is_tree(p->x - dc, p->y + dr) && is_tree(q->x - dc, q->y + dr)) cnt++;
            if (is_tree(p->x + dc, p->y - dr) && is_tree(q->x + dc, q->y - dr)) cnt++;
        }
    return cnt / 4;
}


int main(int argc, char* argv[])
{
    std::println("How many squares does the map contain?\n{}", part_1(argv[1]));
    std::println("Allowing for rotated squares, how many squares does the map contain?\n{}", part_2(argv[1]));
    return 0;
}