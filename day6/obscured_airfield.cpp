//
// Created by Harold on 2026/12/7.
//

#include <algorithm>
#include <array>
#include <deque>
#include <fstream>
#include <limits>
#include <print>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "../utils/str_op.h"

using G = std::unordered_map<int, std::vector<int>>;
using D = std::unordered_map<int, int>;
using P = std::pair<int, int>;
using L = std::unordered_map<int, P>;
using O = std::array<int, 4>;

G build_graph(char const* fn)
{
    std::ifstream ifs(fn);

    G graph;
    std::string line;
    while (std::getline(ifs, line))
    {
        auto from_to = split(line, "-");
        auto from = parse_num<int>(from_to[0]);
        for (auto const& token : split(from_to[1], ","))
        {
            auto to = parse_num<int>(token);
            graph[from].push_back(to);
            graph[to].push_back(from);
        }
    }

    return graph;
}

D build_distances(G const& graph, int start)
{
    D dist{{start, 0}};
    std::deque<int> queue{start};
    while (!queue.empty())
    {
        auto cur = queue.front();
        queue.pop_front();
        for (auto next : graph.at(cur))
            if (dist.try_emplace(next, dist.at(cur) + 1).second)
                queue.push_back(next);
    }

    return dist;
}

int part_1(char const* fn)
{
    auto const graph = build_graph(fn);

    // corner has 2 neighbours
    std::vector<D> corner_distances;
    for (auto const& entry : graph)
        if (entry.second.size() == 2) corner_distances.push_back(build_distances(graph, entry.first));

    int center = 0;
    int smallest_max_dist = std::numeric_limits<int>::max();
    for (auto const& entry : graph)
    {
        int max_dist = 0;
        for (auto const& dist : corner_distances) max_dist = std::max(max_dist, dist.at(entry.first));
        if (max_dist < smallest_max_dist)
        {
            smallest_max_dist = max_dist;
            center = entry.first;
        }
    }

    return center;
}

L build_layout(G const& graph)
{
    // corner has 2 neighbours
    auto is_corner = [&graph](int id) { return graph.at(id).size() == 2; };

    auto corner = std::ranges::find_if(graph, [&](auto const& entry) { return is_corner(entry.first); })->first;
    auto edge_start = graph.at(corner).front();
    auto dist_from_edge_start = build_distances(graph, edge_start);

    // edge
    int edge_end = -1;
    for (auto const& entry : graph)
    {
        auto id = entry.first;
        if (id == corner || !is_corner(id)) continue;
        if (edge_end < 0 || dist_from_edge_start.at(id) < dist_from_edge_start.at(edge_end)) edge_end = id;
    }
    auto dist_from_corner = build_distances(graph, corner);
    auto dist_from_edge_end = build_distances(graph, edge_end);
    auto const edge = dist_from_corner.at(edge_end) + 1;

    // light position in grid coordinates
    L layout;
    for (auto const& entry : graph)
    {
        auto id = entry.first;
        auto row = ((edge - 1) + dist_from_corner.at(id) - dist_from_edge_end.at(id)) / 2;
        auto column = (dist_from_corner.at(id) + dist_from_edge_end.at(id) - (edge - 1)) / 2;
        layout[id] = {row, column};
    }

    return layout;
}

// (x, y) -> (ax + by, cx + dy), signed axis permutations
static std::array<O, 8> const orientations{{{1, 0, 0, 1}, {1, 0, 0, -1}, {-1, 0, 0, 1}, {-1, 0, 0, -1},
                                            {0, 1, 1, 0}, {0, -1, 1, 0}, {0, 1, -1, 0}, {0, -1, -1, 0}}};

P part_2(char const* fn)
{
    auto const layout = build_layout(build_graph(fn));

    std::array<P, 3> const anchors{layout.at(1), layout.at(2), layout.at(3)};
    std::array<P, 3> const targets{P{47, 30}, P{29, 59}, P{56, 35}};

    auto orient = [](P const& p, O const& o)
    {
        auto const [a, b, c, d] = o;
        return P{a * p.first + b * p.second, c * p.first + d * p.second};
    };
    auto shift = [&orient](P const& anchor, P const& target, O const& o)
    {
        auto const oriented = orient(anchor, o);
        return P{target.first - oriented.first, target.second - oriented.second};
    };
    auto place = [&orient](P const& p, O const& o, P const& s)
    {
        auto const oriented = orient(p, o);
        return P{oriented.first + s.first, oriented.second + s.second};
    };

    for (auto const& o : orientations)
    {
        auto s = shift(anchors[0], targets[0], o);
        if (place(anchors[1], o, s) == targets[1] && place(anchors[2], o, s) == targets[2])
            return place(layout.at(2026), o, s);
    }

    return {};
}


int main(int argc, char* argv[])
{
    std::println("What is the ID of the light which is exactly in the middle of the grid?\n{}", part_1(argv[1]));
    std::println("What are the coordinates of the light with ID 2026?\n{}", part_2(argv[1]));
}