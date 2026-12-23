#ifndef GYX_MY_STL_RED_BLACK_TREE_HPP
#define GYX_MY_STL_RED_BLACK_TREE_HPP

#include "utility.hpp"
#include "pair.hpp"
#include <cstddef>

namespace gyx
{
    template <typename T>
    struct RBTnode
    {
        T val;           // 值
        bool is_red;     // 是否是红节点
        RBTnode *left;   // 左孩子
        RBTnode *right;  // 右孩子
        RBTnode *father; // 父节点

        RBTnode(const T &v, bool is_r = true, RBTnode *l = nullptr, RBTnode *r = nullptr, RBTnode *f = nullptr)
            : val(v), is_red(is_r), left(l), right(r), father(f) {}
    };

    template <typename T, typename Cmp = less<>>
    class red_black_tree
    {
    public:
        using node_type = RBTnode<T>;

    private:
        node_type *nil;  // 哨兵叶子空节点，所有叶子共用，只有is_red字段有用，规定为黑色
        node_type *root; // 根节点，规定为黑色
        size_t size_;
        Cmp cmp;

        void right_rotate(node_type *nd) // 右旋操作,变成左孩子的右孩子
        {
            node_type *lft_child = nd->left;
            nd->left = lft_child->right;
            if (lft_child->right != nil) // 防止污染nil节点
            {
                lft_child->right->father = nd;
            }
            lft_child->right = nd;
            lft_child->father = nd->father;
            if (nd->father == nil) // nd原为根，旋转后根要修改
            {
                root = lft_child;
            }
            else if (nd->father->left == nd) // nd原来是左孩子
            {
                nd->father->left = lft_child;
            }
            else // nd原来是右孩子
            {
                nd->father->right = lft_child;
            }
            nd->father = lft_child;
        }

        void left_rotate(node_type *nd) // 左旋操作,变成右孩子的左孩子
        {
            node_type *rht_child = nd->right;
            nd->right = rht_child->left;
            if (rht_child->left != nil) // 防止污染nil节点
            {
                rht_child->left->father = nd;
            }
            rht_child->left = nd;
            rht_child->father = nd->father;
            if (nd->father == nil) // nd原为根，旋转后根要修改
            {
                root = rht_child;
            }
            else if (nd->father->left == nd) // nd原来是左孩子
            {
                nd->father->left = rht_child;
            }
            else // nd原来是右孩子
            {
                nd->father->right = rht_child;
            }
            nd->father = rht_child;
        }

        void insert_fix(node_type *pos) // 修正插入导致的与性质不符,pos应该是一个红色的节点
        {
            node_type *dad = pos->father;
            if (dad == nil) // 如果当前节点是根，要保证是黑的
            {
                pos->is_red = false;
                return;
            }
            else if (!dad->is_red) // 如果父节点是黑的，没有问题
            {
                return;
            }
            else // 父节点是红的，此时违反了两红不相邻的性质。同时由于根是黑的，所以父节点不可能为根，所以祖父节点存在，uncle存在
            {
                node_type *grandpa = dad->father;                               // 祖父
                bool pos_is_lft = dad->left == pos;                             // 当前节点是不是父节点的左孩子
                bool dad_is_lft = grandpa->left == dad;                         // 父节点是不是祖父的左孩子
                node_type *uncle = dad_is_lft ? grandpa->right : grandpa->left; // 叔叔

                if (uncle->is_red) // 如果叔叔为红色，只需让父和叔染成黑色，祖父染成红色
                {
                    uncle->is_red = dad->is_red = false;
                    grandpa->is_red = true;
                    insert_fix(grandpa); // grandpa变成了红色，可能又会破坏更高层，因此需要递归检查/修正grandpa
                }
                else if (dad_is_lft && pos_is_lft) // uncle黑，且是左左插入
                {
                    right_rotate(grandpa); // 对grandpa右旋
                    dad->is_red = false;
                    grandpa->is_red = true; // dad染黑，grandpa染红
                    return;                 // 由于旋转后,根变成了dad且染成了黑色，不会影响更高层，直接结束
                }
                else if (!dad_is_lft && !pos_is_lft) // 右右插入，思路同上
                {
                    left_rotate(grandpa);
                    dad->is_red = false;
                    grandpa->is_red = true;
                    return;
                }
                else if (dad_is_lft && !pos_is_lft) // 左右插入，让dad左旋，然后就变成了左左插入的情况，只是dad和pos互换
                {
                    left_rotate(dad);
                    /*下面的就是LL插入的处理*/
                    right_rotate(grandpa);
                    pos->is_red = false;
                    grandpa->is_red = true;
                    return;
                }
                else // 右左插入，让dad右旋，然后就变成了右右插入的情况，只是dad和pos互换
                {
                    right_rotate(dad);
                    /*下面的就是RR插入的处理*/
                    left_rotate(grandpa);
                    pos->is_red = false;
                    grandpa->is_red = true;
                    return;
                }
            }
        }

    public:
        red_black_tree(Cmp &&c = Cmp{}) : cmp(c) // 空树
        {
            nil = new node_type(T(), false);
            nil->left = nil->right = nil->father = nil;
            root = nil;
            size_ = 0;
        }

        size_t size() const noexcept { return size_; }

        pair<node_type *, node_type *> find(const T &v) // 查找值，返回pair<cur,prev>，如果没找到，cur指针应为nil
        {
            node_type *prev = nil;
            node_type *cur = root;
            while (cur != nil)
            {
                if (cmp(cur->val, v)) // 向右
                {
                    prev = cur;
                    cur = cur->right;
                }
                else if (cmp(v, cur->val)) // 向左
                {
                    prev = cur;
                    cur = cur->left;
                }
                else // 找到了
                {
                    break;
                }
            }
            return pair<node_type *, node_type *>(cur, prev);
        }

        pair<node_type *, bool> insert(const T &v) // 插入一个节点，返回pair<节点指针,是否成功插入>，如果该值已存在，则不覆盖
        {
            if (size_ == 0) // 对空树插入特判，变成单根树
            {
                root = new node_type(v, false, nil, nil, nil);
                size_ = 1;
                return pair<node_type *, true>(root, true);
            }
            pair<node_type *, node_type *> p = find(v);
            if (p.first != nil) // 找到了，直接返回
            {
                return pair<node_type *, bool>(p.first, false);
            }
            else // 没找到，需要插入
            {
                node_type *pos = p.second;
                if (cmp(v, pos->val)) // 插在左边
                {
                    pos->left = new node_type(v, true, nil, nil, pos);
                    pos = pos->left;
                    insert_fix(pos);
                }
                else // 插右边
                {
                    pos->right = new node_type(v, true, nil, nil, pos);
                    pos = pos->right;
                    insert_fix(pos);
                }
            }
            size_++;
            return pair<node_type *, node_type *>(pos, true);
        }
    };

} // namespace gyx

#endif
