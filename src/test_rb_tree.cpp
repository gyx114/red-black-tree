#include "../include/red_black_tree.hpp"
#include <iostream>
using namespace gyx;
int main()
{
    red_black_tree<int> rbt;
    rbt.insert(1);
    rbt.insert(7);
    rbt.insert(3);
    std::cout << "size:" << rbt.size() << "\n";
    std::cout << (rbt.find_val(3).first != rbt.nil) << '\n';
    std::cout << (rbt.find_val(9).first != rbt.nil) << '\n';
}
