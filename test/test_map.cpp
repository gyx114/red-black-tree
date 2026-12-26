#include "../include/map.hpp"
#include <iostream>
using namespace gyx;

int main()
{
    map<int, double> mp({{1, 8.1}, {2, 9.7}});
    mp.insert({{5, 10.6}});
    std::cout << "size:" << mp.size() << '\n';
    for (auto &p : mp)
    {
        std::cout << "key:" << p.first << ",value:" << p.second << '\n';
    }
    std::cout << mp.at(2) << '\n';
    std::cout << mp[2] << '\n';
    std::cout << mp[91] << '\n';
    mp.erase(2);
    for (auto &p : mp)
    {
        std::cout << "key:" << p.first << ",value:" << p.second << '\n';
    }
    mp.insert({{3, 5.1}, {4, 9.7}});
    for (auto &p : mp)
    {
        std::cout << "key:" << p.first << ",value:" << p.second << '\n';
    }
}
