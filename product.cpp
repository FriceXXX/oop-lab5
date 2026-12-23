#include "product.h"

#include <cmath>
#include <cstring>
#include <iomanip>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace {
std::unique_ptr<char[]> copyText(const char* text) {
    if (!text || text[0] == '\0') return {};
    auto copy = std::make_unique<char[]>(std::strlen(text) + 1);
    std::strcpy(copy.get(), text);
    return copy;
}
}

std::size_t Product::live_count_ = 0;

Product::Product(double price) : Product(nullptr, nullptr, price) {}

Product::Product(const char* title, const char* category, double price)
    : title_(copyText(title)), category_(copyText(category)), price_(price) {
    if (!std::isfinite(price) || price < 0) {
        throw std::invalid_argument("Price must be finite and nonnegative");
    }
    ++live_count_;
}

Product::Product(const Product& other) : Product(other.title(), other.category(), other.price()) {}

Product::Product(Product&& other) noexcept
    : title_(std::move(other.title_)), category_(std::move(other.category_)), price_(other.price_) {
    ++live_count_;
}

Product& Product::operator=(Product other) noexcept {
    title_.swap(other.title_);
    category_.swap(other.category_);
    std::swap(price_, other.price_);
    return *this;
}

Product::~Product() {
    --live_count_;
}

const char* Product::title() const noexcept { return title_ ? title_.get() : ""; }

const char* Product::category() const noexcept { return category_ ? category_.get() : ""; }

double Product::price() const noexcept { return price_; }

std::size_t Product::liveCount() noexcept { return live_count_; }

bool Product::operator<(const Product& other) const noexcept { return price_ < other.price_; }

bool Product::operator==(const Product& other) const noexcept { return price_ == other.price_; }

std::ostream& operator<<(std::ostream& out, const Product& product) {
    const auto flags = out.flags();
    const auto precision = out.precision();
    out << product.title() << ' ' << product.category() << ' '
        << std::defaultfloat << std::setprecision(6) << product.price();
    out.flags(flags);
    out.precision(precision);
    return out;
}

PriceBelow::PriceBelow(double limit) : limit_(limit) {
    if (!std::isfinite(limit)) throw std::invalid_argument("Limit must be finite");
}

bool PriceBelow::matches(const Product& product) const { return product.price() < limit_; }

bool AllProducts::matches(const Product&) const { return true; }
