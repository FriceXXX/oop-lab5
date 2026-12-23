#pragma once

#include "product.h"

class Selection {
public:
    using Observer = std::weak_ptr<const Product>;

    Selection() noexcept = default;
    Selection(const Selection& other);
    Selection(Selection&& other) noexcept;
    Selection& operator=(const Selection& other);
    Selection& operator=(Selection&& other) noexcept;
    ~Selection() = default;

    void push(const Observer& observer);
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
    const Observer& operator[](std::size_t index) const;

private:
    void swap(Selection& other) noexcept;

    std::unique_ptr<Observer[]> data_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

std::ostream& operator<<(std::ostream& out, const Selection& selection);

enum class Traversal { ascending, descending };

class ProductTree {
public:
    ProductTree();
    ProductTree(const ProductTree&) = delete;
    ProductTree& operator=(const ProductTree&) = delete;
    ProductTree(ProductTree&& other) noexcept;
    ProductTree& operator=(ProductTree&& other) noexcept;
    ~ProductTree();

    bool insert(const Product& product);
    Selection::Observer find(const Product& key) const noexcept;
    bool remove(const Product& key) noexcept;
    std::size_t size() const noexcept;
    std::size_t height() const noexcept;
    Selection select(const Criterion& criterion, Traversal order = Traversal::ascending) const;

private:
    struct Node;
    std::unique_ptr<Node>* findSlot(const Product& key) noexcept;
    static std::size_t heightOf(const Node* node) noexcept;
    static void collect(const Node* node, const Criterion& criterion,
                        Traversal order, Selection& result);

    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};
