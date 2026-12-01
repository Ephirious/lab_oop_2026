#include "selection.hpp"
#include "apartment.hpp"
#include <limits>
#include <ostream>
#include <stdexcept>
#include <utility>
namespace Housing {
    Selection::Selection() noexcept = default;
    Selection::~Selection() = default;
    Selection::Selection(const Selection& other) : size_(other.size_), capacity_(other.capacity_) {
        if (capacity_ != 0) {
            data_ = std::make_unique<std::weak_ptr<const Apartment>[]>(capacity_);
            for (std::size_t i = 0; i < size_; ++i) { data_[i] = other.data_[i]; }
        }
    }
    Selection::Selection(Selection&& other) noexcept
        : data_(std::move(other.data_)), size_(std::exchange(other.size_, 0)),
          capacity_(std::exchange(other.capacity_, 0)) {}
    Selection& Selection::operator=(const Selection& other) {
        if (this != &other) { Selection copy(other); swap(copy); }
        return *this;
    }
    Selection& Selection::operator=(Selection&& other) noexcept {
        if (this != &other) {
            data_ = std::move(other.data_);
            size_ = std::exchange(other.size_, 0);
            capacity_ = std::exchange(other.capacity_, 0);
        }
        return *this;
    }
    void Selection::swap(Selection& other) noexcept {
        data_.swap(other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }
    void Selection::push_back(std::weak_ptr<const Apartment> apartment) {
        if (size_ == capacity_) {
            constexpr auto limit = std::numeric_limits<std::size_t>::max() / sizeof(std::weak_ptr<const Apartment>);
            if (capacity_ > limit / 2) { throw std::length_error("Selection capacity overflow"); }
            const auto next_capacity = capacity_ == 0 ? 1 : capacity_ * 2;
            auto next = std::make_unique<std::weak_ptr<const Apartment>[]>(next_capacity);
            for (std::size_t i = 0; i < size_; ++i) { next[i] = std::move(data_[i]); }
            data_ = std::move(next);
            capacity_ = next_capacity;
        }
        data_[size_++] = std::move(apartment);
    }
    std::size_t Selection::size() const noexcept { return size_; }
    std::size_t Selection::capacity() const noexcept { return capacity_; }
    bool Selection::empty() const noexcept { return size_ == 0; }
    const std::weak_ptr<const Apartment>& Selection::operator[](std::size_t index) const noexcept { return data_[index]; }
    const std::weak_ptr<const Apartment>& Selection::at(std::size_t index) const {
        if (index >= size_) { throw std::out_of_range("Selection index out of range"); }
        return data_[index];
    }
    std::ostream& operator<<(std::ostream& out, const Selection& selection) {
        out << selection.size_ << '\n';
        for (std::size_t i = 0; i < selection.size_; ++i) {
            if (const auto apartment = selection.data_[i].lock()) { out << *apartment << '\n'; }
            else { out << "[expired]\n"; }
        }
        return out;
    }
}
