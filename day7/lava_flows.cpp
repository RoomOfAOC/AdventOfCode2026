//
// Created by Harold on 2026/12/7.
//

#include <algorithm>
#include <array>
#include <deque>
#include <fstream>
#include <print>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include <z3++.h>

#include "../utils/str_op.h"

using P = std::pair<int, int>;
using F = std::pair<P, std::string>;
using B = std::pair<std::string, std::string>;
using C = std::variant<P, F, B>;
using CMap = std::unordered_map<std::string, C>;
using Resolved = std::unordered_map<std::string, P>;

auto to_int = [](std::string_view n)
{
    if (n.starts_with('+')) n.remove_prefix(1);
    return parse_num<int>(n);
};

// "10606,13707" -> {10606, 13707}
auto at = [](std::string_view cond)
{
    auto nums = split(cond, ",") | std::views::transform(to_int) | std::ranges::to<std::vector>();
    return std::pair{nums.at(0), nums.at(1)};
};

// "+17,-161 from A" -> {{17, -161}, "A"}
auto from = [](std::string_view cond)
{
    auto f = split(cond, " from ");
    return std::pair{at(f.at(0)), std::string(f.at(1))};
};

// "between F and C" -> {"F", "C"}
auto between = [](std::string_view cond)
{
    if (cond.starts_with("between ")) cond.remove_prefix(8);
    auto names = split(cond, " and ");
    return std::pair{std::string(names.at(0)), std::string(names.at(1))};
};

C parse_cond(std::string_view cond)
{
    if (cond.starts_with("at "))
    {
        cond.remove_prefix(3);
        return at(cond);
    }
    if (cond.starts_with("between ")) return between(cond);
    return from(cond);
}

P resolve(std::string const& name, CMap const& cmap, Resolved& cache)
{
    if (auto it = cache.find(name); it != cache.end()) return it->second;

    auto const& cond = cmap.at(name);

    P out;
    if (auto const* p = std::get_if<P>(&cond)) out = *p;
    else if (auto const* f = std::get_if<F>(&cond))
    {
        auto const base = resolve(f->second, cmap, cache);
        out = P{base.first + f->first.first, base.second + f->first.second};
    }
    else
    {
        auto const& b = std::get<B>(cond);
        auto const x = resolve(b.first, cmap, cache);
        auto const y = resolve(b.second, cmap, cache);
        out = P{(x.first + y.first) / 2, (x.second + y.second) / 2};
    }

    cache.emplace(name, out);
    return out;
}

P part_1(char const* fn)
{
    std::ifstream ifs(fn);

    CMap cmap;
    std::string line;
    while (std::getline(ifs, line))
    {
        auto x_cond = split(line, " is ");
        cmap[x_cond[0]] = parse_cond(x_cond[1]);
    }

    Resolved cache;
    return resolve("SHOVEL", cmap, cache);
}

P part_2(char const* fn)
{
    std::ifstream ifs(fn);

    std::vector<std::pair<std::string, C>> conds;
    std::vector<std::string> names;
    std::unordered_map<std::string, int> index;

    auto id = [&](std::string const& name)
    {
        if (auto it = index.find(name); it != index.end()) return it->second;
        int const i = static_cast<int>(names.size());
        names.push_back(name);
        index.emplace(name, i);
        return i;
    };

    std::string line;
    while (std::getline(ifs, line))
    {
        auto x_cond = split(line, " is ");
        if (x_cond.size() != 2) continue;

        auto cond = parse_cond(x_cond[1]);
        id(x_cond[0]);
        if (auto const* f = std::get_if<F>(&cond)) id(f->second);
        else if (auto const* b = std::get_if<B>(&cond))
        {
            id(b->first);
            id(b->second);
        }
        // keep the duplicates
        // BH is -17,+197 from CHDVH
        // BH is -17,+197 from TPFFCN -> x_CHDVH == x_TPFFCN, y_CHDVH == y_TPFFCN
        conds.emplace_back(x_cond[0], cond);
    }

    int const n = static_cast<int>(names.size());

    z3::context ctx;
    z3::solver solver(ctx);

    std::vector<z3::expr> cx, cy;
    cx.reserve(n);
    cy.reserve(n);
    for (auto const& name : names)
    {
        cx.push_back(ctx.real_const(("x_" + name).c_str()));
        cy.push_back(ctx.real_const(("y_" + name).c_str()));
    }

    for (auto const& [name, cond] : conds)
    {
        int const i = index.at(name);
        if (auto const* p = std::get_if<P>(&cond))
            solver.add(cx[i] == p->first && cy[i] == p->second);
        else if (auto const* f = std::get_if<F>(&cond))
        {
            int const j = index.at(f->second);
            solver.add(cx[i] == cx[j] + f->first.first && cy[i] == cy[j] + f->first.second);
        }
        else
        {
            auto const& b = std::get<B>(cond);
            int const j = index.at(b.first), k = index.at(b.second);
            solver.add(2 * cx[i] == cx[j] + cx[k] && 2 * cy[i] == cy[j] + cy[k]);
        }
    }

    auto const status = solver.check();
    if (status != z3::sat)
        throw std::runtime_error(status == z3::unsat ? "location constraints are unsatisfiable"
                                                     : "location constraints undecided: " + solver.reason_unknown());

    z3::model const model = solver.get_model();

    int const j = index.at("X");
    return P{model.eval(cx[j]).get_numeral_int(), model.eval(cy[j]).get_numeral_int()};
}


int main(int argc, char* argv[])
{
    std::println("What are the coordinates of the SHOVEL?\n{}", part_1(argv[1]));

    try
    {
        std::println("What are the coordinates of the X?\n{}", part_2(argv[1]));
    }
    catch (std::exception const& e)
    {
        std::println(stderr, "error: {}", e.what());
    }
}