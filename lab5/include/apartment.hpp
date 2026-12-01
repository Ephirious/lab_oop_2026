#ifndef LAB5_APARTMENT_HPP
#define LAB5_APARTMENT_HPP

#include <cstddef>
#include <iosfwd>
#include <string>

namespace Housing {
    class Apartment {
    public:
        // A key-only reference for search and erasure.
        explicit Apartment(double area);
        Apartment(std::string address, double area, double price);
        Apartment(const Apartment& other);
        Apartment(Apartment&& other) noexcept;
        Apartment& operator=(const Apartment&) = default;
        Apartment& operator=(Apartment&&) noexcept = default;
        ~Apartment();

        [[nodiscard]] const std::string& address() const noexcept;
        [[nodiscard]] double area() const noexcept;
        [[nodiscard]] double price() const noexcept;
        [[nodiscard]] double price_per_square_metre() const noexcept;
        [[nodiscard]] static std::size_t live_count() noexcept;

        friend bool operator<(const Apartment& left, const Apartment& right) noexcept;
        friend bool operator==(const Apartment& left, const Apartment& right) noexcept;
        friend std::ostream& operator<<(std::ostream& out, const Apartment& apartment);

    private:
        std::string address_;
        double area_;
        double price_;
        static std::size_t live_count_;
    };
}
#endif
