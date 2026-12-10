//
// Created by Harold on 2026/12/10.
//

#include <algorithm>
#include <deque>
#include <fstream>
#include <limits>
#include <optional>
#include <print>
#include <ranges>
#include <string>
#include <vector>

#include "../utils/mat.h"

using Region = Mat<char>;

std::vector<Region> read_regions(char const* fn)
{
    std::ifstream ifs(fn);

    std::string line;
    std::vector<Region> regions;
    for (;;)
    {
        Region r;
        int rows = 0, cols = 0;
        bool first = true;
        while (std::getline(ifs, line) && !line.empty())
        {
            for (auto c : line)
            {
                r.data.push_back(c);
                if (first) cols++;
            }
            first = false;
            rows++;
        }
        r.rows = rows;
        r.cols = cols;
        r.data.resize(r.rows * r.cols, 0);

        if (r.rows == 0) break;
        regions.push_back(r);
    }
    return regions;
}

// directly use max int will overflow hungarian
constexpr auto inf = std::numeric_limits<int>::max() / 4;

std::vector<int> distances(Region const& r, Point robot, std::vector<Point> const& shelters)
{
    Mat<int> dist(r.rows, r.cols, -1);
    std::deque<Point> q{robot};
    dist[robot] = 0;
    std::vector<Point> neighbors; neighbors.reserve(4);
    while (!q.empty())
    {
        auto p = q.front();
        q.pop_front();
        neighbors.clear();
        r.find_4_neighbors(p, neighbors);
        for (auto const& n : neighbors)
        {
            if (r[n] == '#' || dist[n] >= 0) continue;
            dist[n] = dist[p] + 1;
            q.push_back(n);
        }
    }

    std::vector<int> ret; ret.reserve(shelters.size());
    for (auto const& s : shelters) ret.push_back(dist[s] < 0 ? inf : dist[s]);
    return ret;
}

// hungarian algorithm: https://en.wikipedia.org/wiki/Hungarian_algorithm
std::vector<int> hungarian(Mat<int> const& a)
{
    int n = a.rows;
    std::vector<int> u(n + 1), v(n + 1), p(n + 1), way(n + 1);
    // reduced cost = a[i][j] - u[i] - v[j]
    for (auto i = 1; i <= n; i++)
    {
        p[0] = i;
        int j0 = 0;
        std::vector<int> minv(n + 1, inf);
        std::vector<char> used(n + 1, 0);
        do
        {
            used[j0] = 1;
            int i0 = p[j0], j1 = 0, delta = inf;
            for (auto j = 1; j <= n; j++)
                if (!used[j])
                {
                    int cur = a[i0 - 1, j - 1] - u[i0] - v[j];  // reduced cist
                    if (cur < minv[j]) minv[j] = cur, way[j] = j0;  // better path
                    if (minv[j] < delta) delta = minv[j], j1 = j;  // global best
                }
            for (auto j = 0; j <= n; j++)
                if (used[j]) u[p[j]] += delta, v[j] -= delta;  // dual shift potentials
                else minv[j] -= delta;  // outside -> lower its potential distance
            j0 = j1;
        } while (p[j0] != 0);
        // backtrace
        do
        {
            int j1 = way[j0];
            p[j0] = p[j1];
            j0 = j1;
        } while (j0);
    }

    std::vector<int> ret(n);
    for (auto j = 1; j <= n; j++) ret[p[j] - 1] = j - 1;
    return ret;
}

size_t min_instructions(Region const& r)
{
    std::vector<Point> robots, shelters;
    for (auto i = 0; i < r.rows; i++)
        for (auto j = 0; j < r.cols; j++)
        {
            if (r[i, j] == '@') robots.emplace_back(i, j);
            if (r[i, j] == 'S') shelters.emplace_back(i, j);
        }

    auto n = robots.size(), m = shelters.size();
    auto k = std::max(n, m);

    Mat<int> cost(k, k, 0);
    for (size_t i = 0; i < n; i++)
    {
        auto dist = distances(r, robots[i], shelters);
        for (size_t j = 0; j < m; j++) cost[i, j] = dist[j];
        for (size_t j = m; j < k; j++) cost[i, j] = inf;
    }

    auto match = hungarian(cost);

    size_t total = 0;
    for (size_t i = 0; i < n; i++) total += cost[i, match[i]];
    return total;
}

size_t part_1(char const* fn)
{
    auto regions = read_regions(fn);
    return *std::ranges::fold_left_first(regions | std::views::transform([](auto const& r) { return min_instructions(r); }), std::multiplies{});
}

int main(int argc, char* argv[])
{
    std::println("What do you get if you multiply these values together?\n{}", part_1(argv[1]));
}
