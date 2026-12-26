#ifndef GYX_MY_STL_RED_BLACK_TREE_HPP
#define GYX_MY_STL_RED_BLACK_TREE_HPP

#include "utility.hpp"
#include "pair.hpp"
#include <cstddef>
#include "tree_traverse.hpp"
#include <iterator> //使用迭代器标签，便于使用标准方法操作迭代器
#include <type_traits>

namespace gyx
{
    struct rbt_base_node // 基础节点，只有left等位置域以及颜色域。且是非模板类，这就避免了对每一种类型都实例化一系列算法
    {
        bool is_red;            // 是否是红节点
        rbt_base_node *left_;   // 左孩子
        rbt_base_node *right_;  // 右孩子
        rbt_base_node *father_; // 父节点

        rbt_base_node *left() { return left_; }
        rbt_base_node *right() { return right_; }
        rbt_base_node *father() { return father_; }

        rbt_base_node(bool is_r = true, rbt_base_node *l = nullptr, rbt_base_node *r = nullptr, rbt_base_node *f = nullptr)
            : is_red(is_r), left_(l), right_(r), father_(f) {}
    };

    template <typename T>
    struct RBTnode : public rbt_base_node
    {
        T val; // 值

        RBTnode(const T &v, bool is_r = true, rbt_base_node *l = nullptr, rbt_base_node *r = nullptr, rbt_base_node *f = nullptr)
            : rbt_base_node(is_r, l, r, f), val(v) {}
    };

    template <typename T, typename Cmp = less<>>
    class red_black_tree
    {
    public:
        using node_type = RBTnode<T>;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using reference = T &;
        using const_reference = const T &;
        using pointer = T *;
        using const_pointer = const T *;

    public:
        rbt_base_node *nil;  // 哨兵叶子空节点，所有叶子共用，只有is_red字段有用，规定为黑色
        rbt_base_node *root; // 根节点，规定为黑色
        rbt_base_node *min_; // 最小节点，便于O(1)复杂度取begin()
        rbt_base_node *max_; // 最大节点，便于O(1)复杂度实现end()--
        size_t size_;
        Cmp cmp; // 比较器。树的查找和删除函数是模板函数，支持键值对按key查找/删除，因此cmp必须能支持key和键值对的比较

    private:
        void right_rotate(rbt_base_node *nd) // 右旋操作,变成左孩子的右孩子
        {
            rbt_base_node *lft_child = nd->left_;
            nd->left_ = lft_child->right_;
            if (lft_child->right_ != nil) // 防止污染nil节点
            {
                lft_child->right_->father_ = nd;
            }
            lft_child->right_ = nd;
            lft_child->father_ = nd->father_;
            if (nd->father_ == nil) // nd原为根，旋转后根要修改
            {
                root = lft_child;
            }
            else if (nd->father_->left_ == nd) // nd原来是左孩子
            {
                nd->father_->left_ = lft_child;
            }
            else // nd原来是右孩子
            {
                nd->father_->right_ = lft_child;
            }
            nd->father_ = lft_child;
        }

        void left_rotate(rbt_base_node *nd) // 左旋操作,变成右孩子的左孩子
        {
            rbt_base_node *rht_child = nd->right_;
            nd->right_ = rht_child->left_;
            if (rht_child->left_ != nil) // 防止污染nil节点
            {
                rht_child->left_->father_ = nd;
            }
            rht_child->left_ = nd;
            rht_child->father_ = nd->father_;
            if (nd->father_ == nil) // nd原为根，旋转后根要修改
            {
                root = rht_child;
            }
            else if (nd->father_->left_ == nd) // nd原来是左孩子
            {
                nd->father_->left_ = rht_child;
            }
            else // nd原来是右孩子
            {
                nd->father_->right_ = rht_child;
            }
            nd->father_ = rht_child;
        }

        void insert_fix(rbt_base_node *pos) // 修正插入导致的红红相邻问题,pos应该是一个红色的节点
        {
            rbt_base_node *dad = pos->father_;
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
                rbt_base_node *grandpa = dad->father_;                                // 祖父
                bool pos_is_lft = dad->left_ == pos;                                  // 当前节点是不是父节点的左孩子
                bool dad_is_lft = grandpa->left_ == dad;                              // 父节点是不是祖父的左孩子
                rbt_base_node *uncle = dad_is_lft ? grandpa->right_ : grandpa->left_; // 叔叔，nil也视为黑色节点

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

        void delete_fix(rbt_base_node *pos) // 修正删除导致的黑高失衡问题，pos应该是一个黑色的节点
        {
            rbt_base_node *dad = pos->father_;
            if (dad == nil) // 到根了，无需修复，整体所有黑高都少1，仍符合性质
            {
                return;
            }
            // 当前位置黑高少1，向兄弟借一个黑高
            bool bro_is_rht = dad->left_ == pos;                            // 兄弟是不是dad的右孩子
            rbt_base_node *brother = bro_is_rht ? dad->right_ : dad->left_; // 兄弟节点，nil节点视为黑色且无红孩子

            if (!brother->is_red) // 兄弟是黑的，有可能有红孩子，这样就能补上黑高
            {
                if (bro_is_rht && brother->right_->is_red) // RR情况，需要对dad左旋
                {
                    rbt_base_node *nephew = brother->right_; // 红侄子
                    left_rotate(dad);
                    // 让新根(bro)染上dad的颜色，并且把dad和红侄子染黑
                    brother->is_red = dad->is_red;
                    dad->is_red = nephew->is_red = false;
                    return;
                }
                else if (!bro_is_rht && brother->left_->is_red) // LL情况，dad右旋
                {
                    rbt_base_node *nephew = brother->left_; // 红侄子
                    right_rotate(dad);
                    // 让新根(bro)染上dad的颜色，并且把dad和红侄子染黑
                    brother->is_red = dad->is_red;
                    dad->is_red = nephew->is_red = false;
                    return;
                }
                else if (bro_is_rht && brother->left_->is_red) // RL情况,先右旋一下兄弟，再染个色，变成RR情况
                {
                    // 此时bro在右边，其左孩子红，右孩子黑(右孩子红的话会被前面的if捕获)
                    rbt_base_node *nephew = brother->left_; // 红侄子
                    right_rotate(brother);
                    nephew->is_red = false; // 红侄子变黑
                    brother->is_red = true; // bro变红

                    // 此时就变成了RR情况
                    left_rotate(dad);
                    nephew->is_red = dad->is_red;
                    dad->is_red = brother->is_red = false;
                    return;
                }
                else if (!bro_is_rht && brother->right_->is_red) // LR情况，bro左旋，染色，变成LL
                {
                    rbt_base_node *nephew = brother->right_;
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

        template <typename K>
        pair<rbt_base_node *, rbt_base_node *> find_val_impl(const K &v) const // 查找值，返回pair<cur,prev>，如果没找到，cur指针应为nil
        {
            rbt_base_node *prev = nil;
            rbt_base_node *cur = root;
            while (cur != nil)
            {
                if (cmp(static_cast<node_type *>(cur)->val, v)) // 向右
                {
                    prev = cur;
                    cur = cur->right_;
                }
                else if (cmp(v, static_cast<node_type *>(cur)->val)) // 向左
                {
                    prev = cur;
                    cur = cur->left_;
                }
                else // 找到了
                {
                    break;
                }
            }
            return pair<rbt_base_node *, rbt_base_node *>(cur, prev);
        }

        pair<rbt_base_node *, bool> insert_impl(const T &v) // 插入一个节点，返回pair<节点指针,是否成功插入>，如果该值已存在，则不覆盖
        {
            if (size_ == 0) // 对空树插入特判，变成单根树
            {
                root = new node_type(v, false, nil, nil, nil);
                min_ = root;
                max_ = root;
                size_ = 1;
                return pair<rbt_base_node *, bool>(root, true);
            }
            pair<rbt_base_node *, rbt_base_node *> p = find_val_impl(v);
            if (p.first != nil) // 找到了，直接返回
            {
                return pair<rbt_base_node *, bool>(p.first, false);
            }
            else // 没找到，需要插入
            {
                rbt_base_node *pos = p.second;
                if (cmp(v, static_cast<node_type *>(pos)->val)) // 插在左边
                {
                    pos->left_ = new node_type(v, true, nil, nil, pos);
                    pos = pos->left_;
                    if (cmp(v, static_cast<node_type *>(min_)->val))
                    {
                        // 更新最小节点
                        min_ = pos;
                    }
                    insert_fix(pos);
                }
                else // 插右边
                {
                    pos->right_ = new node_type(v, true, nil, nil, pos);
                    pos = pos->right_;
                    if (cmp(static_cast<node_type *>(max_)->val, v))
                    {
                        // 更新最大节点
                        max_ = pos;
                    }
                    insert_fix(pos);
                }
                size_++;
                return pair<rbt_base_node *, bool>(pos, true);
            }
        }

        void erase_ptr(rbt_base_node *pos) // 删除一个节点，接收指针
        {
            if (pos == nil) // 空节点，啥也不干
            {
                return;
            }
            int degree = (int)(pos->left_ != nil) + (int)(pos->right_ != nil);
            rbt_base_node *dad = pos->father_;

            if (degree == 1) // 待删节点有一个子树
            {
                // 如果该节点是红色，那么其孩子必然是黑色，但是这样黑高不平衡
                // 所以该节点一定是黑色，并且由于黑高限制，其只能有一个红色孩子，并且这个孩子不能有孩子
                // 直接把这个节点用孩子替代，并让孩子变黑即可
                rbt_base_node *son = (pos->left_ != nil) ? pos->left_ : pos->right_;
                if (dad == nil) // 变根
                {
                    root = son;
                    son->father_ = nil;
                    son->is_red = false;
                    min_ = son; // 这种情况，变成单根树，自然最小节点就是根
                    max_ = son;
                    delete static_cast<node_type *>(pos);
                }
                else
                {
                    if (pos == min_) // 如果待删节点是最小节点，那么删除后下一个最小节点就是它的右孩子(此情况下它只能有一个右孩子)
                    {
                        min_ = son;
                    }
                    else if (pos == max_)
                    {
                        max_ = son;
                    }

                    if (dad->left_ == pos)
                    {
                        dad->left_ = son;
                    }
                    else
                    {
                        dad->right_ = son;
                    }
                    son->father_ = dad;
                    son->is_red = false;
                    delete static_cast<node_type *>(pos);
                }
                size_--;
            }
            else if (degree == 0) // 待删节点没有孩子
            {
                if (pos == min_) // 待删节点是最小值，且没孩子，则删除后的最小节点就是其父节点
                {
                    min_ = dad;
                }
                if (pos == max_)
                {
                    max_ = dad;
                }

                if (pos->is_red) // 如果待删节点是红节点，直接删，无需修正
                {
                    if (dad->left_ == pos)
                    {
                        dad->left_ = nil;
                    }
                    else
                    {
                        dad->right_ = nil;
                    }
                    delete static_cast<node_type *>(pos);
                }
                else // 待删节点是黑节点
                {
                    if (dad == nil) // 没孩子的根，说明是单节点树，直接变成空树
                    {
                        delete static_cast<node_type *>(pos);
                        root = nil;
                        size_ = 0;
                        return;
                    }

                    delete_fix(pos); // 修正黑高
                    if (pos->father_->left_ == pos)
                    {
                        pos->father_->left_ = nil;
                    }
                    else
                    {
                        pos->father_->right_ = nil;
                    }
                    delete static_cast<node_type *>(pos);
                }
                size_--;
            }
            else // 待删节点两个子树，还是和BST一个思路，替代后变成前两种删除情况。此处用左子树最大值代替
            {    // 考虑到pair<const K,V>这种不可赋值类型，swap值的思路不可行，需要新建节点来替代
                // 找左子树最大值
                rbt_base_node *p_lft_max = pos->left_;
                while (p_lft_max->right_ != nil)
                {
                    p_lft_max = p_lft_max->right_;
                }
                node_type *node_to_replace = new node_type(static_cast<node_type *>(p_lft_max)->val, pos->is_red, pos->left_, pos->right_, pos->father_);
                pos->left_->father_ = pos->right_->father_ = node_to_replace;
                if (pos->father_ == nil)
                {
                    root = node_to_replace;
                }
                else
                {
                    if (dad->left_ == pos)
                    {
                        dad->left_ = node_to_replace;
                    }
                    else
                    {
                        dad->right_ = node_to_replace;
                    }
                }
                delete static_cast<node_type *>(pos); // 至此，替换完成

                // 下面要删除的是左子树最大节点
                erase_ptr(p_lft_max);
            }
        }

        template <typename K>
        bool erase_val(const K &v) // 删除值，返回是否成功删除(即是否找到)
        {
            auto [cur, prev] = find_val_impl(v);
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

        template <typename K>
        rbt_base_node *lower_bound_impl(const K &v) const
        {
            rbt_base_node *cur = root;
            rbt_base_node *ret = nil; // 最近的大于等于v的节点
            // 执行一次二叉搜索，维护ret，记录最近一次符合要求的节点，最终ret中就存着lower_bound
            while (cur != nil)
            {
                if (cmp(static_cast<node_type *>(cur)->val, v)) // 当前节点值小于v，向右
                {
                    cur = cur->right_;
                }
                else // 当前节点符合要求，记录，向左
                {
                    ret = cur;
                    if (!cmp(v, static_cast<node_type *>(cur)->val)) // 相等
                    {
                        break;
                    }
                    cur = cur->left_;
                }
            }
            return ret;
        }

        template <typename K>
        rbt_base_node *upper_bound_impl(const K &v) const
        {
            rbt_base_node *cur = root;
            rbt_base_node *ret = nil; // 最近的大于v的节点
            // 执行一次二叉搜索，维护ret，记录最近一次符合要求的节点，最终ret中就存着lower_bound
            while (cur != nil)
            {
                if (cmp(v, static_cast<node_type *>(cur)->val)) // 当前节点值大于v，符合要求，记录,向左
                {
                    ret = cur;
                    cur = cur->left_;
                }
                else // v大于等于当前节点值，向右
                {
                    cur = cur->right_;
                }
            }
            return ret;
        }

    public:
        class const_iterator; // 前向声明
        class iterator        // 迭代器
        {
        public: // typedef
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = T *;
            using reference = T &;

        private:
            friend class red_black_tree;
            rbt_base_node *ptr;
            red_black_tree *outer; // 持有外部指针，便于访问min_,max_,nil_等

        public:
            iterator() : ptr(nullptr), outer(nullptr) {}
            iterator(rbt_base_node *ptr_, red_black_tree *outer_) : ptr(ptr_), outer(outer_) {}
            iterator(const iterator &other) : ptr(other.ptr), outer(other.outer) {}
            iterator &operator=(const iterator &other)
            {
                if (this != &other)
                {
                    ptr = other.ptr;
                    outer = other.outer;
                }
                return *this;
            }

            reference operator*() const { return static_cast<node_type *>(ptr)->val; }
            pointer operator->() const { return &(operator*()); }

            iterator &operator++()
            {
                // 如果有右孩子，取右子树的最小值
                if (ptr->right_ != outer->nil)
                {
                    ptr = ptr->right_;
                    while (ptr->left_ != outer->nil)
                    {
                        ptr = ptr->left_;
                    }
                }
                else
                { // 如果没有右孩子
                    // 如果是父亲的左孩子，则取父节点
                    // 否则一直向上，直到是左孩子
                    while (ptr->father_ != outer->nil && ptr->father_->right_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            iterator operator++(int)
            {
                iterator tmp(*this);
                ++(*this);
                return tmp;
            }

            iterator &operator--()
            {
                if (ptr == outer->nil) // end()--应该得到最大节点
                {
                    ptr = outer->max_;
                }
                // 先看左子树
                else if (ptr->left_ != outer->nil)
                {
                    ptr = ptr->left_;
                    while (ptr->right_ != outer->nil)
                    {
                        ptr = ptr->right_;
                    }
                }
                else
                {
                    while (ptr->father_ != outer->nil && ptr->father_->left_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            iterator operator--(int)
            {
                iterator tmp(*this);
                --(*this);
                return tmp;
            }

            bool operator==(const iterator &other) const noexcept { return ptr == other.ptr; }
            bool operator!=(const iterator &other) const noexcept { return ptr != other.ptr; }

            bool operator==(const const_iterator &other) const noexcept { return ptr == other.ptr; }
            bool operator!=(const const_iterator &other) const noexcept { return ptr != other.ptr; }
        };

        class const_iterator // const迭代器
        {
        public: // typedef
            using iterator_category = std::bidirectional_iterator_tag;
            using value_type = T;
            using difference_type = std::ptrdiff_t;
            using pointer = const T *;
            using reference = const T &;

        private:
            friend class red_black_tree;
            rbt_base_node *ptr;
            const red_black_tree *outer; // 持有外部指针，便于访问min_,max_,nil_等

        public:
            const_iterator() : ptr(nullptr), outer(nullptr) {}
            const_iterator(rbt_base_node *ptr_, const red_black_tree *outer_) : ptr(ptr_), outer(outer_) {}
            const_iterator(const const_iterator &other) : ptr(other.ptr), outer(other.outer) {}
            const_iterator &operator=(const const_iterator &other)
            {
                if (this != &other)
                {
                    ptr = other.ptr;
                    outer = other.outer;
                }
                return *this;
            }

            const_iterator(const iterator &other) : ptr(other.ptr), outer(other.outer) {}

            reference operator*() const { return static_cast<const node_type *>(ptr)->val; }
            pointer operator->() const { return &(operator*()); }

            const_iterator &operator++()
            {
                // 如果有右孩子，取右子树的最小值
                if (ptr->right_ != outer->nil)
                {
                    ptr = ptr->right_;
                    while (ptr->left_ != outer->nil)
                    {
                        ptr = ptr->left_;
                    }
                }
                else
                { // 如果没有右孩子
                    // 如果是父亲的左孩子，则取父节点
                    // 否则一直向上，直到是左孩子
                    while (ptr->father_ != outer->nil && ptr->father_->right_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            const_iterator operator++(int)
            {
                const_iterator tmp(*this);
                ++(*this);
                return tmp;
            }

            const_iterator &operator--()
            {
                if (ptr == outer->nil) // end()--应该得到最大节点
                {
                    ptr = outer->max_;
                }
                // 先看左子树
                else if (ptr->left_ != outer->nil)
                {
                    ptr = ptr->left_;
                    while (ptr->right_ != outer->nil)
                    {
                        ptr = ptr->right_;
                    }
                }
                else
                {
                    while (ptr->father_ != outer->nil && ptr->father_->left_ == ptr)
                    {
                        ptr = ptr->father_;
                    }
                    ptr = ptr->father_;
                }
                return *this;
            }

            const_iterator operator--(int)
            {
                const_iterator tmp(*this);
                --(*this);
                return tmp;
            }

            bool operator==(const const_iterator &other) const noexcept { return ptr == other.ptr; }
            bool operator!=(const const_iterator &other) const noexcept { return ptr != other.ptr; }
        };

        iterator begin() noexcept { return iterator(min_, this); }
        const_iterator begin() const noexcept { return const_iterator(min_, this); }
        iterator end() noexcept { return iterator(nil, this); }
        const_iterator end() const noexcept { return const_iterator(nil, this); }
        const_iterator cbegin() const noexcept { return const_iterator(min_, this); }
        const_iterator cend() const noexcept { return const_iterator(nil, this); }

        explicit red_black_tree(Cmp &&c = Cmp{}) : cmp(move(c)) // 空树
        {
            nil = new rbt_base_node(false);
            nil->left_ = nil->right_ = nil->father_ = nil;
            root = nil;
            min_ = nil;
            max_ = nil;
            size_ = 0;
        }

        explicit red_black_tree(const Cmp &c) : cmp(c) // 空树
        {
            nil = new rbt_base_node(false);
            nil->left_ = nil->right_ = nil->father_ = nil;
            root = nil;
            min_ = nil;
            max_ = nil;
            size_ = 0;
        }

        red_black_tree(const red_black_tree &other) = delete;
        red_black_tree &operator=(const red_black_tree &other) = delete;

        red_black_tree(red_black_tree &&other) : red_black_tree(other.cmp) /*移动后原迭代器失效*/
        {
            // 先利用对方比较器构造空树，再和对方交换结构字段
            swap(nil, other.nil);
            swap(root, other.root);
            swap(min_, other.min_);
            swap(max_, other.max_);
            swap(size_, other.size_);
        }

        red_black_tree &operator=(red_black_tree &&other) /*移动后原迭代器失效*/
        {
            if (this != &other)
            {
                swap(nil, other.nil);
                swap(root, other.root);
                swap(min_, other.min_);
                swap(max_, other.max_);
                swap(size_, other.size_);
                swap(cmp, other.cmp);
            }
            return *this;
        }

        ~red_black_tree()
        {
            post_order_impl_iter(root, [](rbt_base_node *pnode) -> void
                                 { delete static_cast<node_type *>(pnode); }, nil);
            delete nil;
        }

        size_type size() const noexcept { return size_; }
        bool empty() const noexcept { return size_ == 0; }

        size_type clear() // 清空，返回节点个数
        {
            size_t n = size_;
            post_order_impl_iter(root, [](rbt_base_node *pnode) -> void
                                 { delete static_cast<node_type *>(pnode); }, nil);
            min_ = max_ = root = nil;
            size_ = 0;
            return n;
        }

        Cmp comp() const { return cmp; }

        template <typename K>
        iterator find(const K &v) { return iterator(find_val_impl(v).first, this); } // 查找，返回对应迭代器，找不到返回end()
        template <typename K>
        const_iterator find(const K &v) const { return const_iterator(find_val_impl(v).first, this); } // 查找，返回对应迭代器，找不到返回end()
        template <typename K>
        bool contains(const K &v) const { return find(v) != end(); } // 是否找到
        template <typename K>
        iterator lower_bound(const K &v) { return iterator(lower_bound_impl(v), this); } // 第一个大于等于v的元素对应的迭代器
        template <typename K>
        const_iterator lower_bound(const K &v) const { return const_iterator(lower_bound_impl(v), this); } // 第一个大于等于v的元素对应的迭代器
        template <typename K>
        iterator upper_bound(const K &v) { return iterator(upper_bound_impl(v), this); } // 第一个大于v的元素对应的迭代器
        template <typename K>
        const_iterator upper_bound(const K &v) const { return const_iterator(upper_bound_impl(v), this); } // 第一个大于v的元素对应的迭代器

        pair<iterator, bool> insert(const T &v)
        {
            auto p = insert_impl(v);
            return pair<iterator, bool>(iterator(p.first, this), p.second);
        }

        iterator erase(const_iterator pos) // 删除节点，返回后继节点的迭代器
        {
            iterator ret = iterator(pos.ptr, this);
            ret++; // 被删节点的后继
            // 为什么可以在接口层这么操作？
            // 当删除度为0或1的节点时，显然不会引起其他节点地址的变化，后继节点的地址在删前删后不变
            // 当删除度为2的节点时，由于采用左子树最大节点(前驱)来替换，后继节点地址依旧不变
            // 只有用右子树最小节点(后继)替换时，后继地址才会变
            erase_ptr(pos.ptr);
            return ret;
        }

        iterator erase(const_iterator first, const_iterator last) // 删除区间，返回last
        {
            while (first != last)
            {
                first = erase(first);
            }
            return iterator(last.ptr, this);
        }

        template <typename K, typename std::enable_if<!std::is_same<K, const_iterator>::value && !std::is_same<K, iterator>::value, int>::type = 0>
        size_type erase(const K &v) // 按值删除，返回删掉的个数(0/1)
        {
            return erase_val(v);
        }
    };

} // namespace gyx

#endif
