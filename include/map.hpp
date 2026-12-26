#ifndef GYX_MY_STL_MAP_HPP
#define GYX_MY_STL_MAP_HPP

#include "pair.hpp"
#include "red_black_tree.hpp"
#include "utility.hpp"
#include <initializer_list>
#include <stdexcept>

namespace gyx
{
    template <typename K, typename V, typename KeyCmp = less<K>>
    class map
    {
    private:
        struct MapCmp // 传入红黑树的混合比较器，既能比较pair与pair，也能比较pair与key，便于按key查找/删除
        {
            KeyCmp cmp; // 内置一个比较key的比较器
            bool operator()(const pair<const K, V> &l, const pair<const K, V> &r) const
            {
                return cmp(l.first, r.first);
            }
            bool operator()(const pair<const K, V> &l, const K &r) const
            {
                return cmp(l.first, r);
            }
            bool operator()(const K &l, const pair<const K, V> &r) const
            {
                return cmp(l, r.first);
            }
        };

    public:
        using key_type = K;
        using mapped_type = V;
        using value_type = pair<const K, V>;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using key_compare = KeyCmp;
        using pointer = value_type *;
        using const_pointer = const value_type *;
        using reference = value_type &;
        using const_reference = const value_type &;
        using iterator = typename red_black_tree<value_type, MapCmp>::iterator;
        using const_iterator = typename red_black_tree<value_type, MapCmp>::const_iterator;

    private:
        red_black_tree<value_type, MapCmp> rbt;

    public:
        /*---构造/析构--*/
        ~map() {}
        explicit map(key_compare &&c = KeyCmp{}) : rbt(MapCmp{move(c)}) {} // 指定比较器
        explicit map(const key_compare &c) : rbt(MapCmp{c}) {}
        template <typename InputIt>
        map(InputIt first, InputIt last, key_compare &&c = key_compare{}) : rbt(MapCmp{move(c)}) // 区间构造
        {
            for (; first != last; ++first)
            {
                rbt.insert(*first);
            }
        }
        template <typename InputIt>
        map(InputIt first, InputIt last, const key_compare &c) : rbt(MapCmp{c}) // 区间构造
        {
            for (; first != last; ++first)
            {
                rbt.insert(*first);
            }
        }
        map(std::initializer_list<value_type> il, key_compare &&c = key_compare{}) : map(il.begin(), il.end(), move(c)) {}
        map(std::initializer_list<value_type> il, const key_compare &c) : map(il.begin(), il.end(), c) {}
        map(const map &other) = delete;
        map &operator=(const map &other) = delete;

        map(map &&other) : rbt(move(other.rbt)) {}
        map &operator=(map &&other)
        {
            if (this != &other)
            {
                rbt = move(other.rbt);
            }
            return *this;
        }

        /*---容量---*/
        size_type size() const noexcept { return rbt.size(); }
        bool empty() const noexcept { return rbt.empty(); }

        /*---修改器---*/
        size_type clear() { return rbt.clear(); } // 清空，返回原元素数

        pair<iterator, bool> insert(const_reference v) { return rbt.insert(v); } // 插入键值对，返回{节点迭代器，是否新插入}

        template <typename InputIt>
        void insert(InputIt first, InputIt last) // 范围插入，本质是循环插入
        {
            for (; first != last; ++first)
            {
                rbt.insert(*first);
            }
        }

        void insert(std::initializer_list<value_type> il) { insert(il.begin(), il.end()); } // 初始化列表插入，本质是范围插入

        iterator erase(const_iterator pos) { return rbt.erase(pos); }                                // 删除指定节点，返回后继迭代器
        iterator erase(const_iterator first, const_iterator last) { return rbt.erase(first, last); } // 删除区间，返回last
        size_type erase(const key_type &key) { return rbt.erase(key); }                              // 按key删除，返回删除个数(0/1)

        mapped_type &operator[](const key_type &key) // 返回map[key]，不存在则默认构造一个键值对，返回值的引用
        {
            auto it = rbt.find(key);
            if (it == rbt.end()) // 没找到，插入一个
            {
                it = insert({key, mapped_type{}}).first;
            }
            return (*it).second;
        }

        mapped_type &at(const key_type &key) // 存在返回值的引用，不存在抛出std::out_of_range
        {
            auto it = rbt.find(key);
            if (it == rbt.end()) // 没找到
            {
                throw std::out_of_range("查找的键不存在");
            }
            return (*it).second;
        }

        const mapped_type &at(const key_type &key) const // const版本at
        {
            auto it = rbt.find(key);
            if (it == rbt.end()) // 没找到
            {
                throw std::out_of_range("查找的键不存在");
            }
            return (*it).second;
        }

        iterator find(const key_type &key) { return rbt.find(key); }                      // 找不到返回end()
        const_iterator find(const key_type &key) const { return rbt.find(key); }          // 找不到返回end()
        size_type count(const key_type &key) const { return rbt.find(key) != rbt.end(); } // key出现个数(0/1)
        bool contains(const key_type &key) const { return rbt.find(key) != rbt.end(); }   // 是否出现
        iterator lower_bound(const key_type &key) { return rbt.lower_bound(key); }
        const_iterator lower_bound(const key_type &key) const { return rbt.lower_bound(key); }
        iterator upper_bound(const key_type &key) { return rbt.upper_bound(key); }
        const_iterator upper_bound(const key_type &key) const { return rbt.upper_bound(key); }
        pair<iterator, iterator> equal_range(const key_type &key) { return pair<iterator, iterator>(lower_bound(key), upper_bound(key)); }
        pair<const_iterator, const_iterator> equal_range(const key_type &key) const { return pair<const_iterator, const_iterator>(lower_bound(key), upper_bound(key)); }

        /*---迭代器---*/
        iterator begin() noexcept { return rbt.begin(); }
        const_iterator begin() const noexcept { return rbt.begin(); }
        const_iterator cbegin() const noexcept { return rbt.cbegin(); }
        iterator end() noexcept { return rbt.end(); }
        const_iterator end() const noexcept { return rbt.end(); }
        const_iterator cend() const noexcept { return rbt.cend(); }

        /*---其他---*/
        key_compare key_comp() const { return rbt.comp().cmp; }
        void swap(map &other) { gyx::swap(rbt, other.rbt); }
    };

} // namespace gyx

#endif
