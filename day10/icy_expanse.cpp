//
// Created by Harold on 2026/12/10.
//

#include <algorithm>
#include <array>
#include <deque>
#include <fstream>
#include <functional>
#include <limits>
#include <optional>
#include <print>
#include <queue>
#include <ranges>
#include <string>
#include <unordered_map>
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


// up, down, left, right
constexpr int di[4] = {-1, 1, 0, 0};
constexpr int dj[4] = {0, 0, -1, 1};

// robot's reachable area map
struct RobotMap
{
    std::vector<std::array<int, 4>> next_tile_index;  // next_tile_index[tile_index][direction], the tile itself when blocked
    std::vector<int> dist;  // distance to the shelter
    int start{}, goal{};  // tile index
};

// floor fill (BFS)
RobotMap build(Region const& r, Point robot)
{
    // robot's reachable area
    std::vector<Point> tiles{robot};
    // coordinate -> tile index, -1 means outside
    Mat<int> tile_index_at(r.rows, r.cols, -1);
    tile_index_at[robot] = 0;

    std::deque<Point> q{robot};
    std::vector<Point> neighbors;
    neighbors.reserve(4);
    while (!q.empty())
    {
        auto p = q.front();
        q.pop_front();
        neighbors.clear();
        r.find_4_neighbors(p, neighbors);
        for (auto const& n : neighbors)
        {
            if (r[n] == '#' || tile_index_at[n] >= 0) continue;
            tile_index_at[n] = (int)tiles.size();
            tiles.push_back(n);
            q.push_back(n);
        }
    }

    RobotMap map;
    map.next_tile_index.resize(tiles.size());
    for (auto k = 0; k < tiles.size(); k++)
    {
        for (auto d = 0; d < 4; d++)
        {
            Point n{tiles[k].x + di[d], tiles[k].y + dj[d]};
            map.next_tile_index[k][d] = (r.valid_pos(n) && r[n] != '#') ? tile_index_at[n] : k;
        }
        if (r[tiles[k]] == '@') map.start = k;
        if (r[tiles[k]] == 'S') map.goal = k;
    }

    map.dist.assign(tiles.size(), -1);
    map.dist[map.goal] = 0;
    std::deque<int> dq{map.goal};
    while (!dq.empty())
    {
        auto u = dq.front();
        dq.pop_front();
        for (auto d = 0; d < 4; d++)
        {
            auto v = map.next_tile_index[u][d];
            if (v != u && map.dist[v] < 0) map.dist[v] = map.dist[u] + 1, dq.push_back(v);
        }
    }
    return map;
}

// group tile indices, one tile index per robot
// state in Node
using TileIndices = std::vector<int>;

size_t min_instructions_2(Region const& r)
{
    std::vector<RobotMap> robots;
    for (auto i = 0; i < r.rows; i++)
        for (auto j = 0; j < r.cols; j++)
            if (r[i, j] == '@') robots.push_back(build(r, {i, j}));

    size_t const n = robots.size();

    // states
    TileIndices start(n), goal(n);
    for (size_t k = 0; k < n; k++) start[k] = robots[k].start, goal[k] = robots[k].goal;

    // estimated remaining
    auto heuristic = [&](TileIndices const& tile_indices) {
        // 0: every robot is blocked
        int h = 0;
        for (size_t k = 0; k < n; k++) h = std::max(h, robots[k].dist[tile_indices[k]]);
        return h;
    };

    // A*
    struct Node
    {
        int estimate;  // = steps + remaining: estimated instructions at this state
        int steps;  // instructions broadcasted
        TileIndices tile_indices;  // tile index every robot stands on

        bool operator<(Node const& other) const { return estimate > other.estimate; }
    };

    std::priority_queue<Node> pq;
    std::unordered_map<TileIndices, int> best;  // record fewest steps for each state

    best[start] = 0;
    pq.push({heuristic(start), 0, start});

    while (!pq.empty())
    {
        auto step = pq.top();
        pq.pop();

        if (auto it = best.find(step.tile_indices); it == best.end() || it->second != step.steps) continue;  // stale
        if (step.tile_indices == goal) return step.steps;

        for (auto d = 0; d < 4; d++)
        {
            TileIndices next_tile_indices(n);
            for (size_t k = 0; k < n; k++) next_tile_indices[k] = robots[k].next_tile_index[step.tile_indices[k]][d];

            if (auto it = best.find(next_tile_indices); it != best.end() && it->second <= step.steps + 1) continue;
            best[next_tile_indices] = step.steps + 1;
            pq.push({step.steps + 1 + heuristic(next_tile_indices), step.steps + 1, next_tile_indices});
        }
    }
    return 0;
}

size_t part_2(char const* fn)
{
    auto regions = read_regions(fn);
    return *std::ranges::fold_left_first(regions | std::views::transform([](auto const& r) { return min_instructions_2(r); }), std::multiplies{});
}

int main(int argc, char* argv[])
{
    std::println("What do you get if you multiply these values together?\n{}", part_1(argv[1]));
    std::println("What do you get if you multiply these values together?\n{}", part_2(argv[1]));
}
