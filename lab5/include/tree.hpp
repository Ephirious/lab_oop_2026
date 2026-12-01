#ifndef LAB5_TREE_HPP
#define LAB5_TREE_HPP
#include "selection.hpp"
#include <cstddef>
#include <memory>
namespace Housing {
    class Apartment;
    class Criterion;
    class Tree {
    public:
        Tree() noexcept;
        ~Tree();
        Tree(const Tree&) = delete;
        Tree& operator=(const Tree&) = delete;
        Tree(Tree&& other) noexcept;
        Tree& operator=(Tree&& other) noexcept;
        bool insert(const Apartment& apartment);
        bool erase(const Apartment& reference);
        [[nodiscard]] std::weak_ptr<const Apartment> find(const Apartment& reference) const noexcept;
        [[nodiscard]] std::size_t size() const noexcept;
        [[nodiscard]] std::size_t height() const noexcept;
        [[nodiscard]] Selection select(const Criterion& criterion) const;
        [[nodiscard]] Selection traverse(bool descending = false) const;
    private:
        struct Node;
        std::unique_ptr<Node> root_;
        std::size_t size_ = 0;
        static std::size_t node_height(const Node* node) noexcept;
        static void collect(const Node* node, const Criterion* criterion, Selection& result, bool descending);
    };
}
#endif
