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
    const auto result = audit_subtree(tree.root, tree.nil, tree.nil, std::nullopt, std::nullopt);
    assert(result.node_count == tree.size());

    for (int value : expected)
    {
        if (tree.find_val_impl(value).first == tree.nil)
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
            const auto result = tree.insert_impl(value);
            assert(result.second == did_insert);
            assert(verify_tree(tree, expected));
        }

        std::vector<int> deletions(expected.begin(), expected.end());
        std::reverse(deletions.begin(), deletions.end());
        for (int value : deletions)
        {
            audit_context = "sequence " + std::to_string(sequence) + " erasing " + std::to_string(value);
            assert(tree.erase_val(value));
            expected.erase(value);
            assert(verify_tree(tree, expected));
        }
        assert(!tree.erase_val(12345));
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
                const auto result = tree.insert_impl(value);
                assert(result.second == did_insert);
            }
            else
            {
                audit_context = "random seed " + std::to_string(seed) + " step " + std::to_string(step) + " erasing " + std::to_string(value);
                const bool did_erase = expected.erase(value) != 0;
                assert(tree.erase_val(value) == did_erase);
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
        tree.insert_impl(value);
    }

    audit_context = "erasing a node with two children";
    assert(tree.erase_val(10));
    expected.erase(10);
    return verify_tree(tree, expected);
}

void test_move_operations()
{
    red_black_tree<int> source;
    std::set<int> source_values{1, 3, 5, 7, 9};
    for (int value : source_values)
    {
        source.insert_impl(value);
    }

    red_black_tree<int> moved(std::move(source));
    assert(verify_tree(moved, source_values));
    assert(verify_tree(source, {}));

    red_black_tree<int> destination;
    std::set<int> old_destination_values{-4, -2};
    for (int value : old_destination_values)
    {
        destination.insert_impl(value);
    }

    destination = std::move(moved);
    assert(verify_tree(destination, source_values));
    assert(verify_tree(moved, old_destination_values));
}

int main()
{
    red_black_tree<int> rbt;
    rbt.insert_impl(1);
    rbt.insert_impl(7);
    rbt.insert_impl(3);
    std::cout << "size:" << rbt.size() << "\n";
    std::cout << (rbt.find_val_impl(3).first != rbt.nil) << '\n';
    std::cout << (rbt.find_val_impl(9).first != rbt.nil) << '\n';

    assert(verify_tree(rbt, {1, 3, 7}));
    test_move_operations();
    test_insert_and_delete_sequences();
    const unsigned failed_seeds = test_randomized_operations();
    const bool two_child_erase_passed = test_two_child_erase();
    std::cout << "randomized seeds failing: " << failed_seeds << "/32\n";
    std::cout << "two-child erase: " << (two_child_erase_passed ? "passed" : "failed") << '\n';
    return failed_seeds == 0 && two_child_erase_passed ? 0 : 1;
}
