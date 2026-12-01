#ifndef LAB5_SELECTION_HPP
#define LAB5_SELECTION_HPP
#include <cstddef>
#include <iosfwd>
#include <memory>
namespace Housing {
    class Apartment;
    class Selection {
    public:
        Selection() noexcept;
        Selection(const Selection& other);
        Selection(Selection&& other) noexcept;
        Selection& operator=(const Selection& other);
        Selection& operator=(Selection&& other) noexcept;
        ~Selection();
        void push_back(std::weak_ptr<const Apartment> apartment);
        void swap(Selection& other) noexcept;
        [[nodiscard]] std::size_t size() const noexcept;
        [[nodiscard]] std::size_t capacity() const noexcept;
        [[nodiscard]] bool empty() const noexcept;
        [[nodiscard]] const std::weak_ptr<const Apartment>& operator[](std::size_t index) const noexcept;
        [[nodiscard]] const std::weak_ptr<const Apartment>& at(std::size_t index) const;
        friend std::ostream& operator<<(std::ostream& out, const Selection& selection);
    private:
        std::unique_ptr<std::weak_ptr<const Apartment>[]> data_;
        std::size_t size_ = 0;
        std::size_t capacity_ = 0;
    };
}
#endif
