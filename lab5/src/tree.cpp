#include "tree.hpp"
#include "apartment.hpp"
#include "criterion.hpp"
#include <algorithm>
#include <stdexcept>
#include <utility>
namespace Housing {
    struct Tree::Node {
        explicit Node(const Apartment& value) : value(std::make_shared<Apartment>(value)) {}
        std::shared_ptr<Apartment> value;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
    };
    // Node is complete at the definitions of every special member.
    Tree::Tree() noexcept = default;
    Tree::~Tree() = default;
    Tree::Tree(Tree&& other) noexcept
        : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}
    Tree& Tree::operator=(Tree&& other) noexcept {
        if (this != &other) {
            root_ = std::move(other.root_);
            size_ = std::exchange(other.size_, 0);
        }
        return *this;
    }
    bool Tree::insert(const Apartment& apartment) {
        if (apartment.address().empty()) {
            throw std::invalid_argument("Cannot insert a key-only reference or a moved-from apartment");
        }
        auto* link = &root_;
        while (*link) {
            if (apartment < *(*link)->value) { link = &(*link)->left; }
            else if (*(*link)->value < apartment) { link = &(*link)->right; }
            else { return false; }
        }
        *link = std::make_unique<Node>(apartment);
        ++size_;
        return true;
    }
    std::weak_ptr<const Apartment> Tree::find(const Apartment& reference) const noexcept {
        const auto* node = root_.get();
        while (node) {
            if (reference < *node->value) { node = node->left.get(); }
            else if (*node->value < reference) { node = node->right.get(); }
            else { return node->value; }
        }
        return {};
    }
    bool Tree::erase(const Apartment& reference) {
        auto* link = &root_;
        while (*link) {
            if (reference < *(*link)->value) { link = &(*link)->left; }
            else if (*(*link)->value < reference) { link = &(*link)->right; }
            else { break; }
        }
        if (!*link) { return false; }
        if ((*link)->left && (*link)->right) {
            auto* successor = &(*link)->right;
            while ((*successor)->left) { successor = &(*successor)->left; }
            // Transfer the record itself, preserving the successor's identity.
            (*link)->value = std::move((*successor)->value);
            auto removed = std::move(*successor);
            *successor = std::move(removed->right);
        } else {
            auto removed = std::move(*link);
            *link = removed->left ? std::move(removed->left) : std::move(removed->right);
        }
        --size_;
        return true;
    }
    std::size_t Tree::size() const noexcept { return size_; }
    std::size_t Tree::node_height(const Node* node) noexcept {
        return node ? 1 + std::max(node_height(node->left.get()), node_height(node->right.get())) : 0;
    }
    std::size_t Tree::height() const noexcept { return node_height(root_.get()); }
    void Tree::collect(const Node* node, const Criterion* criterion, Selection& result, bool descending) {
        if (!node) { return; }
        collect(descending ? node->right.get() : node->left.get(), criterion, result, descending);
        if (!criterion || criterion->matches(*node->value)) { result.push_back(node->value); }
        collect(descending ? node->left.get() : node->right.get(), criterion, result, descending);
    }
    Selection Tree::select(const Criterion& criterion) const {
        Selection result;
        collect(root_.get(), &criterion, result, false);
        return result;
    }
    Selection Tree::traverse(bool descending) const {
        Selection result;
        collect(root_.get(), nullptr, result, descending);
        return result;
    }
}
