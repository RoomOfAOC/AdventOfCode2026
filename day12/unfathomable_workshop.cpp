//
// Created by Harold on 2026/12/14.
//

#include <algorithm>
#include <array>
#include <fstream>
#include <limits>
#include <print>
#include <queue>
#include <ranges>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../utils/mat.h"

using G = Mat<char>;

G parse_grid(std::ifstream& ifs)
{
    G g;
    std::string line;
    int rows = 0, cols = 0;
    bool first = true;
    while (std::getline(ifs, line) && !line.empty())
    {
        for (auto c : line)
        {
            g.data.push_back(c);
            if (first) cols++;
        }
        first = false;
        rows++;
    }
    g.rows = rows;
    g.cols = cols;
    g.data.resize(g.rows * g.cols, 0);
    return g;
}

struct Room
{
    char name;
    G recursive;
    G mundane;
};

template <> struct std::formatter<Room>
{
    constexpr auto parse(auto& ctx) { return ctx.begin(); }

    auto format(Room const& r, auto& ctx) const { return std::format_to(ctx.out(), "Room \"{}\":\n{}\n{}\n", r.name, r.recursive, r.mundane); }
};

using RM = std::unordered_map<char, Room>;

RM parse_rooms(char const* fn)
{
    std::ifstream ifs(fn);
    std::string line;

    RM rm;
    char name;
    while (std::getline(ifs, line))
    {
        if (line.starts_with("Room"))
        {
            name = line[6];
            std::getline(ifs, line);
            rm[name] = Room{.name = name, .recursive = parse_grid(ifs), .mundane = parse_grid(ifs)};
        }
    }
    return rm;
}

constexpr long long INF = std::numeric_limits<long long>::max() / 4;

// room always opens at the centre of each wall
// only the four centre doors of a block can be part of a path at every recursion level 
using BlockCentreDoorDistances = std::array<std::array<long long, 4>, 4>;  // W(0), E(1), N(2), S(3)
using RoomCentreDoorDistances = std::unordered_map<char, BlockCentreDoorDistances>;

BlockCentreDoorDistances base_distances(G const& g)
{
    auto const d = static_cast<int>(g.rows);
    auto const m = d / 2;
    std::array<Point, 4> const doors{Point{m, 0}, Point{m, d - 1}, Point{0, m}, Point{d - 1, m}};

    BlockCentreDoorDistances s;
    for (auto& row : s) row.fill(INF);

    for (auto a = 0; a < 4; a++)
    {
        if (g[doors[a]] != '.') continue;

        std::vector<int> dist(g.rows * g.cols, -1);
        std::queue<Point> q;
        dist[doors[a].x * g.cols + doors[a].y] = 0;
        q.push(doors[a]);
        while (!q.empty())
        {
            auto p = q.front();
            q.pop();
            std::vector<Point> neighbors;
            g.find_4_neighbors(p, neighbors);
            for (auto const n : neighbors)
                if (g[n] == '.' && dist[n.x * g.cols + n.y] < 0)
                {
                    dist[n.x * g.cols + n.y] = dist[p.x * g.cols + p.y] + 1;
                    q.push(n);
                }
        }
        for (auto b = 0; b < 4; b++)
            if (auto pos = doors[b].x * g.cols + doors[b].y; dist[pos] >= 0) s[a][b] = dist[pos];
    }
    return s;
}

std::vector<long long> dijkstra(std::vector<std::vector<std::pair<int, long long>>> const& adj, std::vector<int> const& sources)
{
    std::vector<long long> dist(adj.size(), INF);
    std::priority_queue<std::pair<long long, int>, std::vector<std::pair<long long, int>>, std::greater<>> pq;
    for (auto s : sources)
    {
        dist[s] = 0;
        pq.emplace(0, s);
    }
    while (!pq.empty())
    {
        auto [d, u] = pq.top();
        pq.pop();
        if (d != dist[u]) continue;
        for (auto [v, w] : adj[u])
            if (d + w < dist[v])
            {
                dist[v] = d + w;
                pq.emplace(dist[v], v);
            }
    }
    return dist;
}

struct Level
{
    RoomCentreDoorDistances room_distances;
    std::unordered_map<char, long long> west_east;  // any W boundary door -> any E boundary door
};

// recusively expand
// every block is a D x D grid of the previous level's blocks
Level expand(RoomCentreDoorDistances const& prev, RM const& rooms)
{
    auto const d = static_cast<int>(rooms.begin()->second.mundane.rows);
    auto const mid = d / 2;
    auto const n = d * d * 4;
    auto id = [d](int i, int j, int side) { return (i * d + j) * 4 + side; };
    std::array<int, 4> const anchors{id(mid, 0, 0), id(mid, d - 1, 1), id(0, mid, 2), id(d - 1, mid, 3)};

    Level next;
    for (auto const& [name, room] : rooms)
    {
        std::vector<std::vector<std::pair<int, long long>>> adj(n);
        auto link = [&adj](int u, int v, long long w)
        {
            adj[u].emplace_back(v, w);
            adj[v].emplace_back(u, w);
        };

        for (auto i = 0; i < d; i++)
            for (auto j = 0; j < d; j++)
            {
                // inside subblock
                auto const& sub = prev.at(room.recursive[i, j]);
                for (auto a = 0; a < 4; a++)
                    for (auto b = a + 1; b < 4; b++)
                        if (sub[a][b] < INF) link(id(i, j, a), id(i, j, b), sub[a][b]);

                // across seam
                if (j + 1 < d) link(id(i, j, 1), id(i, j + 1, 0), 1);  // right neighbor: E door -> its W door
                if (i + 1 < d) link(id(i, j, 3), id(i + 1, j, 2), 1);  // bottom neighbor: S door -> its N door
            }

        BlockCentreDoorDistances s;
        for (auto& row : s) row.fill(INF);
        for (auto a = 0; a < 4; a++)
        {
            auto dist = dijkstra(adj, {anchors[a]});
            for (auto b = 0; b < 4; b++) s[a][b] = dist[anchors[b]];
            s[a][a] = 0;
        }
        next.room_distances[name] = s;

        std::vector<int> west, east;
        for (auto i = 0; i < d; i++)
        {
            west.push_back(id(i, 0, 0));
            east.push_back(id(i, d - 1, 1));
        }
        auto dist = dijkstra(adj, west);
        long long best = INF;
        for (auto e : east) best = std::min(best, dist[e]);
        next.west_east[name] = best;
    }
    return next;
}

size_t part_1(char const* fn)
{
    auto const rm = parse_rooms(fn);

    Level cur;
    for (auto const& [name, room] : rm) cur.room_distances[name] = base_distances(room.mundane);

    // 1 + 8
    for (auto level = 0; level < 9; level++) cur = expand(cur.room_distances, rm);

    return cur.west_east.at('T');
}

int main(int argc, char* argv[])
{
    std::println("What is the fewest steps required to get from any empty space in the leftmost column to any empty space in the rightmost column?\n{}", part_1(argv[1]));
}