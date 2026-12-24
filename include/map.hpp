#ifndef GYX_MY_STL_MAP_HPP
#define GYX_MY_STL_MAP_HPP

#include "pair.hpp"
#include "red_black_tree.hpp"
#include "utility.hpp"
#include <initializer_list>

namespace gyx
{
    template <typename K, typename V, typename KeyCmp = less<K>>
    class map
    {
    public:
        using value_type = pair<const K, V>;

    private:
        struct MapCmp // 对pair的比较器
        {
            KeyCmp cmp;
            bool operator()(const pair<const K, V> l, const pair<const K, V> r) const
            {
                return cmp(l.first, r.first);
            }
        };

        red_black_tree<value_type, MapCmp> rbt;

    public:
        map() : rbt() {}

        explicit map(KeyCmp &&c) : rbt(MapCmp{move(c)}) {} // 指定比较器

        template <typename InputIt>
        map(InputIt first, InputIt last, KeyCmp &&c = KeyCmp{}) : rbt(MapCmp{move(c)}) // 区间构造
        {
            for (auto it = first; it != last; it++)
            {
                rbt.insert(*it);
            }
        }

        map(std::initializer_list<value_type> il, KeyCmp &&c = KeyCmp{}) : map(il.begin(), il.end(), move(c)) {}

        map(const map &other) = delete;
        map &operator=(const map &other) = delete;

        map(map &&other) noexcept : rbt(move(other.rbt)) {}
        map &operator=(map &&other) noexcept
        {
            if (this != &other)
            {
                rbt = move(other.rbt);
            }
            return *this;
        }
    };

} // namespace gyx

#endif
