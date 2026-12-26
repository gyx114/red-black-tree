#include "../include/red_black_tree.hpp"
#include <algorithm>
#include <cassert>
#include <iostream>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace gyx;

std::string audit_context;
bool detailed_diagnostics = true;

struct subtree_result
{
    std::size_t node_count;
    int black_height;
};

subtree_result audit_subtree(const rbt_base_node *node, const rbt_base_node *nil,
                             const rbt_base_node *parent, std::optional<int> lower,
                             std::optional<int> upper)
{
    if (node == nil)
    {
        return {0, 1};
    }

    assert(node->father_ == parent);
    const int value = static_cast<const RBTnode<int> *>(node)->val;
    assert(!lower || *lower < value);
    assert(!upper || value < *upper);

    if (node->is_red)
    {
        assert(!node->left_->is_red);
        assert(!node->right_->is_red);
    }

    const auto left = audit_subtree(node->left_, nil, node, lower, value);
    const auto right = audit_subtree(node->right_, nil, node, value, upper);
    assert(left.black_height == right.black_height);

    return {
        left.node_count + right.node_count + 1,
        left.black_height + (node->is_red ? 0 : 1)};
}

void collect_values(const rbt_base_node *node, const rbt_base_node *nil, std::vector<int> &values)
{
    if (node == nil)
    {
        return;
    }
    collect_values(node->left_, nil, values);
    values.push_back(static_cast<const RBTnode<int> *>(node)->val);
    collect_values(node->right_, nil, values);
}

bool verify_tree(red_black_tree<int> &tree, const std::set<int> &expected)
{
    assert(!tree.nil->is_red);
    assert(tree.nil->left_ == tree.nil);
    assert(tree.nil->right_ == tree.nil);
    assert(tree.nil->father_ == tree.nil);
    assert(tree.size() == expected.size());

    if (tree.root == tree.nil)
    {
        assert(expected.empty());
        return true;
    }

    assert(!tree.root->is_red);
    assert(tree.root->father_ == tree.nil);
    assert(*tree.begin() == *expected.begin());
    auto last = tree.end();
    --last;
    assert(*last == *expected.rbegin());
    const auto result = audit_subtree(tree.root, tree.nil, tree.nil, std::nullopt, std::nullopt);
    assert(result.node_count == tree.size());

    for (int value : expected)
    {
        if (tree.find(value) == tree.end())
        {
            std::cerr << "missing value " << value << " after " << audit_context << '\n';
            if (detailed_diagnostics)
            {
                std::vector<int> actual;
                collect_values(tree.root, tree.nil, actual);
                std::cerr << "expected:";
                for (int item : expected)
                {
                    std::cerr << ' ' << item;
                }
                std::cerr << "\nactual:";
                for (int item : actual)
                {
                    std::cerr << ' ' << item;
                }
                std::cerr << '\n';
                detailed_diagnostics = false;
            }
            return false;
        }
    }
    return true;
}

void test_insert_and_delete_sequences()
{
    const std::vector<std::vector<int>> insertions = {
        {10, 5, 1}, {10, 15, 20}, {10, 5, 7}, {10, 15, 13}, {8, 4, 12, 2, 6, 10, 14, 1, 3, 5, 7, 9, 11, 13, 15}};

    for (std::size_t sequence = 0; sequence < insertions.size(); ++sequence)
    {
        const auto &insertion = insertions[sequence];
        red_black_tree<int> tree;
        std::set<int> expected;
        for (int value : insertion)
        {
            audit_context = "sequence " + std::to_string(sequence) + " inserting " + std::to_string(value);
            const bool did_insert = expected.insert(value).second;
            const auto result = tree.insert(value);
            assert(result.second == did_insert);
            assert(verify_tree(tree, expected));
        }

        std::vector<int> deletions(expected.begin(), expected.end());
        std::reverse(deletions.begin(), deletions.end());
        for (int value : deletions)
        {
            audit_context = "sequence " + std::to_string(sequence) + " erasing " + std::to_string(value);
            assert(tree.erase(value) == 1);
            expected.erase(value);
            assert(verify_tree(tree, expected));
        }
        assert(tree.erase(12345) == 0);
    }
}

unsigned test_randomized_operations()
{
    unsigned failed_seeds = 0;
    for (unsigned seed = 0; seed < 32; ++seed)
    {
        red_black_tree<int> tree;
        std::set<int> expected;
        std::mt19937 rng(seed);
        std::uniform_int_distribution<int> value_dist(-128, 128);
        std::uniform_int_distribution<int> operation_dist(0, 1);

        bool seed_valid = true;
        for (int step = 0; step < 600; ++step)
        {
            const int value = value_dist(rng);
            if (operation_dist(rng) == 0)
            {
                audit_context = "random seed " + std::to_string(seed) + " step " + std::to_string(step) + " inserting " + std::to_string(value);
                const bool did_insert = expected.insert(value).second;
                const auto result = tree.insert(value);
                assert(result.second == did_insert);
            }
            else
            {
                audit_context = "random seed " + std::to_string(seed) + " step " + std::to_string(step) + " erasing " + std::to_string(value);
                const bool did_erase = expected.erase(value) != 0;
                assert(tree.erase(value) == (did_erase ? 1 : 0));
            }
            if (!verify_tree(tree, expected))
            {
                seed_valid = false;
                break;
            }
        }
        if (!seed_valid)
        {
            ++failed_seeds;
        }
    }
    return failed_seeds;
}

bool test_two_child_erase()
{
    red_black_tree<int> tree;
    std::set<int> expected{5, 10, 15};
    for (int value : expected)
    {
        tree.insert(value);
    }

    audit_context = "erasing a node with two children";
    assert(tree.erase(10) == 1);
    expected.erase(10);
    return verify_tree(tree, expected);
}

void test_move_operations()
{
    red_black_tree<int> source;
    std::set<int> source_values{1, 3, 5, 7, 9};
    for (int value : source_values)
    {
        source.insert(value);
    }

    red_black_tree<int> moved(std::move(source));
    assert(verify_tree(moved, source_values));
    assert(verify_tree(source, {}));

    red_black_tree<int> destination;
    std::set<int> old_destination_values{-4, -2};
    for (int value : old_destination_values)
    {
        destination.insert(value);
    }

    destination = std::move(moved);
    assert(verify_tree(destination, source_values));
    assert(verify_tree(moved, old_destination_values));
}

void test_iterator_and_lookup_interfaces()
{
    red_black_tree<int> tree;
    for (int value : {5, 2, 8, 1, 3, 7, 9})
    {
        const auto inserted = tree.insert(value);
        assert(inserted.second);
        assert(*inserted.first == value);
    }

    assert(!tree.insert(5).second);
    assert(tree.contains(3));
    assert(!tree.contains(4));
    assert(*tree.find(7) == 7);
    assert(tree.find(4) == tree.end());

    const std::vector<int> ascending{1, 2, 3, 5, 7, 8, 9};
    auto it = tree.begin();
    for (int value : ascending)
    {
        assert(it != tree.end());
        assert(*it == value);
        ++it;
    }
    assert(it == tree.end());

    auto reverse = tree.end();
    for (auto value = ascending.rbegin(); value != ascending.rend(); ++value)
    {
        --reverse;
        assert(*reverse == *value);
    }
    assert(reverse == tree.begin());
    auto last = tree.end();
    --last;
    assert(*last == 9);

    const auto &const_tree = tree;
    auto const_it = const_tree.cbegin();
    assert(*const_it == 1);
    ++const_it;
    assert(*const_it == 2);
    assert(const_tree.cend() == const_tree.end());

    const std::vector<std::pair<int, int>> bounds{
        {0, 1}, {1, 1}, {4, 5}, {5, 5}, {6, 7}, {9, 9}, {10, 0}};
    for (const auto &bound : bounds)
    {
        const auto lower = tree.lower_bound(bound.first);
        if (bound.second == 0)
        {
            assert(lower == tree.end());
        }
        else
        {
            assert(lower != tree.end());
            assert(*lower == bound.second);
        }
    }
    assert(*tree.upper_bound(5) == 7);
    assert(tree.upper_bound(9) == tree.end());

    auto next = tree.erase(tree.find(5));
    assert(*next == 7);
    auto after_range = tree.erase(tree.lower_bound(2), tree.lower_bound(8));
    assert(*after_range == 8);
    assert(verify_tree(tree, {1, 8, 9}));
    assert(tree.clear() == 3);
    assert(tree.empty());
    assert(tree.begin() == tree.end());
}

int main()
{
    red_black_tree<int> rbt;
    rbt.insert(1);
    rbt.insert(7);
    rbt.insert(3);
    std::cout << "size:" << rbt.size() << "\n";
    std::cout << (rbt.find(3) != rbt.end()) << '\n';
    std::cout << (rbt.find(9) != rbt.end()) << '\n';

    assert(verify_tree(rbt, {1, 3, 7}));
    test_move_operations();
    test_insert_and_delete_sequences();
    const unsigned failed_seeds = test_randomized_operations();
    const bool two_child_erase_passed = test_two_child_erase();
    test_iterator_and_lookup_interfaces();
    std::cout << "randomized seeds failing: " << failed_seeds << "/32\n";
    std::cout << "two-child erase: " << (two_child_erase_passed ? "passed" : "failed") << '\n';
    return failed_seeds == 0 && two_child_erase_passed ? 0 : 1;
}
