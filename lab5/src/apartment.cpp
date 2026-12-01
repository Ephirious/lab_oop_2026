#include "apartment.hpp"

#include <cmath>
#include <ostream>
#include <stdexcept>
#include <utility>

namespace Housing {
    std::size_t Apartment::live_count_ = 0;
    Apartment::Apartment(double area) : area_(area), price_(0) {
        if (!std::isfinite(area) || area <= 0) {
            throw std::invalid_argument("Area must be finite and positive");
        }
        ++live_count_;
    }
    Apartment::Apartment(std::string address, double area, double price)
        : address_(std::move(address)), area_(area), price_(price) {
        if (address_.empty() || !std::isfinite(area) || area <= 0 ||
            !std::isfinite(price) || price < 0 || !std::isfinite(price / area)) {
            throw std::invalid_argument("Address must be nonempty; area positive; price nonnegative and finite");
        }
        ++live_count_;
    }
    Apartment::Apartment(const Apartment& other)
        : address_(other.address_), area_(other.area_), price_(other.price_) { ++live_count_; }
    Apartment::Apartment(Apartment&& other) noexcept
        : address_(std::move(other.address_)), area_(other.area_), price_(other.price_) { ++live_count_; }
    Apartment::~Apartment() { --live_count_; }
    const std::string& Apartment::address() const noexcept { return address_; }
    double Apartment::area() const noexcept { return area_; }
    double Apartment::price() const noexcept { return price_; }
    double Apartment::price_per_square_metre() const noexcept { return price_ / area_; }
    std::size_t Apartment::live_count() noexcept { return live_count_; }
    bool operator<(const Apartment& left, const Apartment& right) noexcept { return left.area_ < right.area_; }
    bool operator==(const Apartment& left, const Apartment& right) noexcept { return left.area_ == right.area_; }
    std::ostream& operator<<(std::ostream& out, const Apartment& apartment) {
        return out << apartment.address_ << ' ' << apartment.area_ << ' ' << apartment.price_;
    }
}
