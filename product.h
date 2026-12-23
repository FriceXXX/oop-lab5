#pragma once

#include <cstddef>
#include <iosfwd>
#include <memory>

class Product {
public:
    explicit Product(double price);
    Product(const char* title, const char* category, double price);
    Product(const Product& other);
    Product(Product&& other) noexcept;
    Product& operator=(Product other) noexcept;
    ~Product();

    const char* title() const noexcept;
    const char* category() const noexcept;
    double price() const noexcept;
    static std::size_t liveCount() noexcept;

    bool operator<(const Product& other) const noexcept;
    bool operator==(const Product& other) const noexcept;

private:
    std::unique_ptr<char[]> title_;
    std::unique_ptr<char[]> category_;
    double price_;
    static std::size_t live_count_;
};

std::ostream& operator<<(std::ostream& out, const Product& product);

class Criterion {
public:
    virtual ~Criterion() = default;
    virtual bool matches(const Product& product) const = 0;
};

class PriceBelow final : public Criterion {
public:
    explicit PriceBelow(double limit);
    bool matches(const Product& product) const override;

private:
    double limit_;
};

class AllProducts final : public Criterion {
public:
    bool matches(const Product& product) const override;
};
