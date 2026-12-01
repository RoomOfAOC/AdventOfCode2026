//
// Created by Harold on 2026/12/1.
//

#include <algorithm>
#include <fstream>
#include <functional>
#include <numeric>
#include <print>
#include <ranges>
#include <unordered_map>
#include <utility>
#include <vector>

using P = std::pair<int, int>;
using VP = std::vector<P>;

auto id_cnt_pairs(char const* fn) -> VP
{
    std::ifstream ifs(fn);
    std::unordered_map<int, int> cnt;
    std::ranges::for_each(std::views::istream<int>(ifs), [&cnt](int id) { cnt[id]++; });
    return cnt | std::ranges::to<VP>();
}

template <typename Comp> long product_of_top3(char const* fn, Comp comp)
{
    auto pairs = id_cnt_pairs(fn);
    std::ranges::partial_sort(pairs, pairs.begin() + std::min(size_t{3}, pairs.size()), comp, &P::second);
    return std::ranges::fold_left(pairs | std::views::take(3) | std::views::keys, 1L, std::multiplies<>{});
}

long part_1(char const* fn)
{
    return product_of_top3(fn, std::ranges::greater{});
}

long part_2(char const* fn)
{
    return product_of_top3(fn, std::ranges::less{});
}

int main(int argc, char* argv[])
{
    std::println("What do you get if you multiply together the three IDs which appear most often?\n{}", part_1(argv[1]));
    std::println("What do you get if you multiply together the three IDs which appear least often?\n{}", part_2(argv[1]));
    return 0;
}