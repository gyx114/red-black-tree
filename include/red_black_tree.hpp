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

    public:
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

        void insert_fix(node_type *pos) // 修正插入导致的红红相邻问题,pos应该是一个红色的节点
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
                node_type *uncle = dad_is_lft ? grandpa->right : grandpa->left; // 叔叔，nil也视为黑色节点

                if (uncle->is_red) // 如果叔叔为红色，只需让父和叔染成黑色，祖父染成红色，使得黑高平衡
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

        void delete_fix(node_type *pos) // 修正删除导致的黑高失衡问题，pos应该是一个黑色的节点
        {
            node_type *dad = pos->father;
            if (dad == nil) // 到根了，无需修复，整体所有黑高都少1，仍符合性质
            {
                return;
            }
            // 当前位置黑高少1，向兄弟借一个黑高
            bool bro_is_rht = dad->left == pos;                       // 兄弟是不是dad的右孩子
            node_type *brother = bro_is_rht ? dad->right : dad->left; // 兄弟节点，nil节点视为黑色且无红孩子

            if (!brother->is_red) // 兄弟是黑的，有可能有红孩子，这样就能补上黑高
            {
                if (bro_is_rht && brother->right->is_red) // RR情况，需要对dad左旋
                {
                    node_type *nephew = brother->right; // 红侄子
                    left_rotate(dad);
                    // 让新根(bro)染上dad的颜色，并且把dad和红侄子染黑
                    brother->is_red = dad->is_red;
                    dad->is_red = nephew->is_red = false;
                    return;
                }
                else if (!bro_is_rht && brother->left->is_red) // LL情况，dad右旋
                {
                    node_type *nephew = brother->left; // 红侄子
                    right_rotate(dad);
                    // 让新根(bro)染上dad的颜色，并且把dad和红侄子染黑
                    brother->is_red = dad->is_red;
                    dad->is_red = nephew->is_red = false;
                    return;
                }
                else if (bro_is_rht && brother->left->is_red) // RL情况,先右旋一下兄弟，再染个色，变成RR情况
                {
                    // 此时bro在右边，其左孩子红，右孩子黑(右孩子红的话会被前面的if捕获)
                    node_type *nephew = brother->left; // 红侄子
                    right_rotate(brother);
                    nephew->is_red = false; // 红侄子变黑
                    brother->is_red = true; // bro变红

                    // 此时就变成了RR情况
                    left_rotate(dad);
                    nephew->is_red = dad->is_red;
                    dad->is_red = brother->is_red = false;
                    return;
                }
                else if (!bro_is_rht && brother->right->is_red) // LR情况，bro左旋，染色，变成LL
                {
                    node_type *nephew = brother->right;
                    left_rotate(brother);
                    nephew->is_red = false;
                    brother->is_red = true;

                    right_rotate(dad);
                    nephew->is_red = dad->is_red;
                    dad->is_red = brother->is_red = false;
                    return;
                }
                else // 兄弟没有红孩子，也就是说兄弟和侄子们都是黑的
                {
                    if (dad->is_red) // 如果父亲是红色，直接把兄弟变红，然后父亲变黑，便可平衡黑高
                    {
                        brother->is_red = true;
                        dad->is_red = false;
                        return;
                    }
                    else // 父亲是黑色，这下真没招了，没有红色能补黑高了，只能先平衡兄弟之间的黑高，然后交给上层去补
                    {
                        // 把兄弟变红，这样左右黑高都平衡，但是总体上看，从父亲开始的子树的黑高比其他要少1，需要继续修复父亲
                        brother->is_red = true;
                        delete_fix(dad);
                        // 其实父亲红和黑可以合并成一个逻辑，就是兄弟变红，然后继续修复父亲，只不过需要多一个判断:
                        // 如果pos是红节点，变黑即可(红变黑自然可以让这个子树黑高+1)
                    }
                }
            }
            else // 兄弟是红的,对dad做一个旋转，并交换dad和兄弟的颜色，此时又变成了兄弟黑的情况了
            {
                if (bro_is_rht) // 兄弟在右边，对dad左旋
                {
                    left_rotate(dad);
                }
                else // 兄弟在左，对dad右旋
                {
                    right_rotate(dad);
                }
                brother->is_red = dad->is_red;
                dad->is_red = true;
                // 此时又变成了兄弟黑的情况，递归一下吧
                delete_fix(pos);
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
                return pair<node_type *, bool>(root, true);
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
                size_++;
                return pair<node_type *, bool>(pos, true);
            }
        }

        void erase_ptr(node_type *pos) // 删除一个节点，接收指针
        {
            if (pos == nil) // 空节点，啥也不干
            {
                return;
            }
            int degree = (int)(pos->left != nil) + (int)(pos->right != nil);
            node_type *dad = pos->father;

            if (degree == 1) // 待删节点有一个子树
            {
                // 如果该节点是红色，那么其孩子必然是黑色，但是这样黑高不平衡
                // 所以该节点一定是黑色，并且由于黑高限制，其只能有一个红色孩子，并且这个孩子不能有孩子
                // 直接把这个节点用孩子替代，并让孩子变黑即可
                node_type *son = (pos->left != nil) ? pos->left : pos->right;
                if (dad == nil) // 变根
                {
                    root = son;
                    son->father = nil;
                    son->is_red = false;
                    delete pos;
                }
                else
                {
                    if (dad->left == pos)
                    {
                        dad->left = son;
                    }
                    else
                    {
                        dad->right = son;
                    }
                    son->father = dad;
                    son->is_red = false;
                    delete pos;
                }
                size_--;
            }
            else if (degree == 0) // 待删节点没有孩子
            {
                if (pos->is_red) // 如果待删节点是红节点，直接删，无需修正
                {
                    if (dad->left == pos)
                    {
                        dad->left = nil;
                    }
                    else
                    {
                        dad->right = nil;
                    }
                    delete pos;
                }
                else // 待删节点是黑节点
                {
                    if (dad == nil) // 没孩子的根，说明是单节点树，直接变成空树
                    {
                        delete pos;
                        root = nil;
                        size_ = 0;
                        return;
                    }

                    delete_fix(pos); // 修正黑高
                    if (pos->father->left == pos)
                    {
                        pos->father->left = nil;
                    }
                    else
                    {
                        pos->father->right = nil;
                    }
                    delete pos;
                }
                size_--;
            }
            else // 待删节点两个子树，还是和BST一个思路，替代后变成前两种删除情况。此处用左子树最大值代替
            {    // 考虑到pair<const K,V>这种不可赋值类型，swap值的思路不可行，需要新建节点来替代
                // 找左子树最大值
                node_type *p_lft_max = pos->left;
                while (p_lft_max->right != nil)
                {
                    p_lft_max = p_lft_max->right;
                }
                node_type *node_to_replace = new node_type(pos->val, pos->is_red, pos->left, pos->right, pos->father);
                pos->left->father = pos->right->father = node_to_replace;
                if (pos->father == nil)
                {
                    root = node_to_replace;
                }
                else
                {
                    if (dad->left == pos)
                    {
                        dad->left = node_to_replace;
                    }
                    else
                    {
                        dad->right = node_to_replace;
                    }
                }
                delete pos; // 至此，替换完成

                // 下面要删除的是左子树最大节点
                erase_ptr(p_lft_max);
            }
        }

        bool erase_val(const T &v) // 删除值，返回是否成功删除(即是否找到)
        {
            auto [cur, prev] = find(v);
            if (cur == nil) // 没找到
            {
                return false;
            }
            else
            {
                erase_ptr(cur);
                return true;
            }
        }
    };

} // namespace gyx

#endif
