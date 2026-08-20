/**
* implement a container like std::map
*/
#ifndef SJTU_MAP_HPP
#define SJTU_MAP_HPP

// only for std::less<T>
#include <functional>
#include <cstddef>
#include "utility.hpp"
#include "exceptions.hpp"

namespace sjtu {

template<
   class Key,
   class T,
   class Compare = std::less <Key>
   > class map {
  public:
   typedef pair<const Key, T> value_type;

   class const_iterator;

  private:
   // Forward declaration
   struct Node;

   // Tree node structure for AVL tree
   struct Node {
       value_type* data;
       Node* left;
       Node* right;
       Node* parent;
       int height;

       // For the head/sentinel node only
       Node() : data(nullptr), left(nullptr), right(nullptr), parent(nullptr), height(0) {}

       // Construct from value_type
       Node(const value_type& val) : data(nullptr), left(nullptr), right(nullptr), parent(nullptr), height(1) {
           data = static_cast<value_type*>(::operator new(sizeof(value_type)));
           new (data) value_type(val);
       }

       ~Node() {
           if (data) {
               data->~value_type();
               ::operator delete(data);
           }
       }
   };

   // Sentinel node for end()
   Node* head;

   // Compare functor
   Compare comp;

   size_t count_;  // renamed from count to avoid conflict

  public:
   class iterator {
     friend class map;
     friend class const_iterator;

      private:
       Node* node;
       const map* container;

      public:
       iterator() : node(nullptr), container(nullptr) {}
       iterator(Node* n, const map* c) : node(n), container(c) {}

       iterator(const iterator &other) : node(other.node), container(other.container) {}

       // iter++
       iterator operator++(int) {
           iterator temp = *this;
           ++(*this);
           return temp;
       }

       // ++iter
       iterator &operator++() {
           if (!node || !node->data) {
               throw invalid_iterator();
           }

           // Find successor
           if (node->right) {
               node = node->right;
               while (node->left)
                   node = node->left;
           } else {
               Node* parent = node->parent;
               while (parent && parent->data && node == parent->right) {
                   node = parent;
                   parent = parent->parent;
               }
               node = parent;
           }
           return *this;
       }

       // iter--
       iterator operator--(int) {
           iterator temp = *this;
           --(*this);
           return temp;
       }

       // --iter
       iterator &operator--() {
           if (!node) {
               throw invalid_iterator();
           }

           if (!node->data) {
               node = container->find_max(container->root());
               if (!node) {
                   throw invalid_iterator();
               }
               return *this;
           }

           // Find predecessor
           if (node->left) {
               node = node->left;
               while (node->right)
                   node = node->right;
           } else {
               Node* parent = node->parent;
               while (parent->data && node == parent->left) {
                   node = parent;
                   parent = parent->parent;
               }
               if (!parent->data) {
                   throw invalid_iterator();
               }
               node = parent;
           }
           return *this;
       }

       value_type &operator*() const {
           if (!node || !node->data)
               throw invalid_iterator();
           return *(node->data);
       }

       bool operator==(const iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       bool operator==(const const_iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }

       value_type *operator->() const noexcept {
           return node ? node->data : nullptr;
       }
   };

   class const_iterator {
     friend class map;
     friend class iterator;

      private:
       Node* node;
       const map* container;

      public:
       const_iterator() : node(nullptr), container(nullptr) {}
       const_iterator(Node* n, const map* c) : node(n), container(c) {}

       const_iterator(const const_iterator &other) : node(other.node), container(other.container) {}

       const_iterator(const iterator &other) : node(other.node), container(other.container) {}

       const_iterator operator++(int) {
           const_iterator temp = *this;
           ++(*this);
           return temp;
       }

       const_iterator &operator++() {
           if (!node || !node->data) {
               throw invalid_iterator();
           }

           if (node->right) {
               node = node->right;
               while (node->left)
                   node = node->left;
           } else {
               Node* parent = node->parent;
               while (parent && parent->data && node == parent->right) {
                   node = parent;
                   parent = parent->parent;
               }
               node = parent;
           }
           return *this;
       }

       const_iterator operator--(int) {
           const_iterator temp = *this;
           --(*this);
           return temp;
       }

       const_iterator &operator--() {
           if (!node) {
               throw invalid_iterator();
           }

           if (!node->data) {
               node = container->find_max(container->root());
               if (!node) {
                   throw invalid_iterator();
               }
               return *this;
           }

           if (node->left) {
               node = node->left;
               while (node->right)
                   node = node->right;
           } else {
               Node* parent = node->parent;
               while (parent->data && node == parent->left) {
                   node = parent;
                   parent = parent->parent;
               }
               if (!parent->data) {
                   throw invalid_iterator();
               }
               node = parent;
           }
           return *this;
       }

       const value_type &operator*() const {
           if (!node || !node->data)
               throw invalid_iterator();
           return *(node->data);
       }

       bool operator==(const const_iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       bool operator==(const iterator &rhs) const {
           return node == rhs.node && container == rhs.container;
       }

       bool operator!=(const const_iterator &rhs) const {
           return !(*this == rhs);
       }

       bool operator!=(const iterator &rhs) const {
           return !(*this == rhs);
       }

       const value_type *operator->() const noexcept {
           return node ? node->data : nullptr;
       }
   };

  private:
   // Get the height of a node (nullptr = 0)
   int get_height(Node* node) const {
       return (node == nullptr) ? 0 : node->height;
   }

   // Update the height of a node based on children
   void update_height(Node* node) {
       int lh = get_height(node->left);
       int rh = get_height(node->right);
       node->height = 1 + ((lh > rh) ? lh : rh);
   }

   // Get balance factor
   int get_balance(Node* node) const {
       return (node == nullptr) ? 0 : get_height(node->left) - get_height(node->right);
   }

   // Right rotation
   Node* rotate_right(Node* y) {
       Node* x = y->left;
       Node* T2 = x->right;

       x->parent = y->parent;
       y->parent = x;
       if (T2) T2->parent = y;

       x->right = y;
       y->left = T2;

       update_height(y);
       update_height(x);
       return x;
   }

   // Left rotation
   Node* rotate_left(Node* x) {
       Node* y = x->right;
       Node* T2 = y->left;

       y->parent = x->parent;
       x->parent = y;
       if (T2) T2->parent = x;

       y->left = x;
       x->right = T2;

       update_height(x);
       update_height(y);
       return y;
   }

   // Rebalance the tree after insertion
   Node* rebalance(Node* node) {
       update_height(node);
       int balance = get_balance(node);

       // Left Left Case
       if (balance > 1 && get_balance(node->left) >= 0)
           return rotate_right(node);

       // Left Right Case
       if (balance > 1 && get_balance(node->left) < 0) {
           node->left = rotate_left(node->left);
           return rotate_right(node);
       }

       // Right Right Case
       if (balance < -1 && get_balance(node->right) <= 0)
           return rotate_left(node);

       // Right Left Case
       if (balance < -1 && get_balance(node->right) > 0) {
           node->right = rotate_right(node->right);
           return rotate_left(node);
       }

       return node;
   }

   // Find the min node (leftmost)
   Node* find_min(Node* node) const {
       if (!node) return nullptr;
       while (node->left)
           node = node->left;
       return node;
   }

   // Find the max node (rightmost)
   Node* find_max(Node* node) const {
       if (!node) return nullptr;
       while (node->right)
           node = node->right;
       return node;
   }

   // Get root from head
   Node*& root() const {
       return head->left;
   }

   // Set root
   void set_root(Node* node) {
       head->left = node;
       if (node) node->parent = head;
   }

   // Internal insert function
   Node* insert_recursive(Node* node, Node* parent, const value_type& value, bool& inserted, Node*& result) {
       if (node == nullptr) {
           Node* new_node = new Node(value);
           new_node->parent = parent;
           inserted = true;
           result = new_node;
           count_++;
           return new_node;
       }

       if (comp(value.first, node->data->first)) {
           node->left = insert_recursive(node->left, node, value, inserted, result);
       } else if (comp(node->data->first, value.first)) {
           node->right = insert_recursive(node->right, node, value, inserted, result);
       } else {
           inserted = false;
           result = node;
           return node;
       }

       return rebalance(node);
   }

   // Find node by key (returns nullptr if not found)
   Node* find_node(const Key& key) const {
       Node* curr = root();
       while (curr) {
           if (comp(key, curr->data->first)) {
               curr = curr->left;
           } else if (comp(curr->data->first, key)) {
               curr = curr->right;
           } else {
               return curr;
           }
       }
       return nullptr;
   }

   // Delete a node recursively
   Node* remove_recursive(Node* node, Node* to_remove) {
       if (node == nullptr)
           return nullptr;

       if (node == to_remove) {
           // Node with only one child or no child
           if ((node->left == nullptr) || (node->right == nullptr)) {
               Node* temp = node->left ? node->left : node->right;
               Node* parent_node = node->parent;

               if (temp == nullptr) {
                   // No child case
                   delete node;
                   count_--;
                   return nullptr;
               } else {
                   // One child case
                   temp->parent = parent_node;
                   delete node;
                   count_--;
                   return temp;
               }
           } else {
               // Node with two children: Get inorder successor
               Node* temp = find_min(node->right);

               // Swap the data pointers (much cleaner than moving)
               value_type* temp_data = node->data;
               node->data = temp->data;
               temp->data = temp_data;

               // Now delete the successor from the right subtree
               node->right = remove_recursive(node->right, temp);
           }
       } else if (comp(to_remove->data->first, node->data->first)) {
           node->left = remove_recursive(node->left, to_remove);
       } else {
           node->right = remove_recursive(node->right, to_remove);
       }

       if (node == nullptr)
           return nullptr;

       return rebalance(node);
   }

   // Deep copy tree
   Node* copy_tree(Node* other_node, Node* parent) {
       if (other_node == nullptr)
           return nullptr;

       Node* new_node = new Node(*(other_node->data));
       new_node->parent = parent;
       new_node->height = other_node->height;
       new_node->left = copy_tree(other_node->left, new_node);
       new_node->right = copy_tree(other_node->right, new_node);

       return new_node;
   }

   // Delete entire tree
   void delete_tree(Node* node) {
       if (node == nullptr)
           return;
       delete_tree(node->left);
       delete_tree(node->right);
       delete node;
   }

  public:
   map() : count_(0) {
       head = new Node();
   }

   map(const map &other) : count_(0) {
       head = new Node();
       set_root(copy_tree(other.root(), head));
       count_ = other.count_;
   }

   map &operator=(const map &other) {
       if (this == &other)
           return *this;

       clear();
       set_root(copy_tree(other.root(), head));
       count_ = other.count_;
       return *this;
   }

   ~map() {
       clear();
       delete head;
   }

   T &at(const Key &key) {
       Node* node = find_node(key);
       if (!node)
           throw index_out_of_bound();
       return node->data->second;
   }

   const T &at(const Key &key) const {
       Node* node = find_node(key);
       if (!node)
           throw index_out_of_bound();
       return node->data->second;
   }

   T &operator[](const Key &key) {
       Node* node = find_node(key);
       if (node)
           return node->data->second;

       value_type val(key, T());
       auto result = insert(val);
       return result.first->second;
   }

   const T &operator[](const Key &key) const {
       return at(key);
   }

   iterator begin() {
       Node* min_node = find_min(root());
       if (min_node)
           return iterator(min_node, this);
       return end();
   }

   const_iterator cbegin() const {
       Node* min_node = find_min(root());
       if (min_node)
           return const_iterator(min_node, this);
       return cend();
   }

   iterator end() {
       return iterator(head, this);
   }

   const_iterator cend() const {
       return const_iterator(const_cast<Node*>(head), this);
   }

   bool empty() const {
       return count_ == 0;
   }

   size_t size() const {
       return count_;
   }

   void clear() {
       delete_tree(root());
       set_root(nullptr);
       count_ = 0;
   }

   pair<iterator, bool> insert(const value_type &value) {
       bool inserted = false;
       Node* result_node = nullptr;
       set_root(insert_recursive(root(), head, value, inserted, result_node));
       return pair<iterator, bool>(iterator(result_node, this), inserted);
   }

   void erase(iterator pos) {
       if (pos.container != this || !pos.node || !pos.node->data) {
           throw invalid_iterator();
       }

       set_root(remove_recursive(root(), pos.node));
   }

   size_t count(const Key &key) const {
       return find_node(key) ? 1 : 0;
   }

   iterator find(const Key &key) {
       Node* node = find_node(key);
       if (node)
           return iterator(node, this);
       return end();
   }

   const_iterator find(const Key &key) const {
       Node* node = find_node(key);
       if (node)
           return const_iterator(node, this);
       return cend();
   }
};

}

#endif
