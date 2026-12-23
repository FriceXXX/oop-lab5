#include "tree.h"

#include <ostream>
#include <stdexcept>
#include <utility>

Selection::Selection(const Selection& other)
    : data_(other.capacity_ ? std::make_unique<Observer[]>(other.capacity_) : nullptr),
      size_(other.size_), capacity_(other.capacity_) {
    for (std::size_t i = 0; i < size_; ++i) data_[i] = other.data_[i];
}

Selection::Selection(Selection&& other) noexcept { swap(other); }

Selection& Selection::operator=(const Selection& other) {
    if (this != &other) {
        Selection copy(other);
        swap(copy);
    }
    return *this;
}

Selection& Selection::operator=(Selection&& other) noexcept {
    if (this != &other) {
        Selection moved(std::move(other));
        swap(moved);
    }
    return *this;
}

void Selection::swap(Selection& other) noexcept {
    data_.swap(other.data_);
    std::swap(size_, other.size_);
    std::swap(capacity_, other.capacity_);
}

void Selection::push(const Observer& observer) {
    if (size_ == capacity_) {
        const auto capacity = capacity_ == 0 ? 1 : 2 * capacity_;
        auto next = std::make_unique<Observer[]>(capacity);
        for (std::size_t i = 0; i < size_; ++i) next[i] = data_[i];
        next[size_] = observer;
        data_ = std::move(next);
        capacity_ = capacity;
    } else {
        data_[size_] = observer;
    }
    ++size_;
}

std::size_t Selection::size() const noexcept { return size_; }

std::size_t Selection::capacity() const noexcept { return capacity_; }

bool Selection::empty() const noexcept { return size_ == 0; }

const Selection::Observer& Selection::operator[](std::size_t index) const {
    if (index >= size_) throw std::out_of_range("Selection index");
    return data_[index];
}

std::ostream& operator<<(std::ostream& out, const Selection& selection) {
    out << selection.size() << " records\n";
    for (std::size_t i = 0; i < selection.size(); ++i) {
        if (const auto product = selection[i].lock()) {
            out << *product << '\n';
        } else {
            out << "[expired]\n";
        }
    }
    return out;
}

struct ProductTree::Node {
    explicit Node(const Product& value) : product(std::make_shared<const Product>(value)) {}

    std::shared_ptr<const Product> product;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
};

ProductTree::ProductTree() = default;

ProductTree::ProductTree(ProductTree&& other) noexcept
    : root_(std::move(other.root_)), size_(std::exchange(other.size_, 0)) {}

ProductTree& ProductTree::operator=(ProductTree&& other) noexcept {
    if (this != &other) {
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

ProductTree::~ProductTree() = default;

std::unique_ptr<ProductTree::Node>* ProductTree::findSlot(const Product& key) noexcept {
    auto* slot = &root_;
    while (*slot && *(*slot)->product != key) {
        slot = key < *(*slot)->product ? &(*slot)->left : &(*slot)->right;
    }
    return slot;
}

bool ProductTree::insert(const Product& product) {
    auto* slot = findSlot(product);
    if (*slot) return false;
    *slot = std::make_unique<Node>(product);
    ++size_;
    return true;
}

Selection::Observer ProductTree::find(const Product& key) const noexcept {
    const Node* node = root_.get();
    while (node) {
        if (key == *node->product) return node->product;
        node = key < *node->product ? node->left.get() : node->right.get();
    }
    return {};
}

bool ProductTree::remove(const Product& key) noexcept {
    auto* slot = findSlot(key);
    if (!*slot) return false;
    if (!(*slot)->left || !(*slot)->right) {
        auto removed = std::move(*slot);
        *slot = removed->left ? std::move(removed->left) : std::move(removed->right);
    } else {
        auto* successor = &(*slot)->right;
        while ((*successor)->left) successor = &(*successor)->left;
        auto removed = std::move(*successor);
        (*slot)->product = std::move(removed->product);
        *successor = std::move(removed->right);
    }
    --size_;
    return true;
}

std::size_t ProductTree::size() const noexcept { return size_; }

std::size_t ProductTree::height() const noexcept { return heightOf(root_.get()); }

std::size_t ProductTree::heightOf(const Node* node) noexcept {
    if (!node) return 0;
    const auto left = heightOf(node->left.get());
    const auto right = heightOf(node->right.get());
    return 1 + (left > right ? left : right);
}

Selection ProductTree::select(const Criterion& criterion, Traversal order) const {
    Selection result;
    collect(root_.get(), criterion, order, result);
    return result;
}

void ProductTree::collect(const Node* node, const Criterion& criterion,
                          Traversal order, Selection& result) {
    if (!node) return;
    if (order == Traversal::ascending) {
        collect(node->left.get(), criterion, order, result);
    } else {
        collect(node->right.get(), criterion, order, result);
    }
    if (criterion.matches(*node->product)) result.push(node->product);
    if (order == Traversal::ascending) {
        collect(node->right.get(), criterion, order, result);
    } else {
        collect(node->left.get(), criterion, order, result);
    }
}
