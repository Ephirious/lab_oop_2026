#include "criterion.hpp"
#include "apartment.hpp"
#include <cmath>
#include <stdexcept>
namespace Housing {
    PricePerSquareMetreBelow::PricePerSquareMetreBelow(double maximum) : maximum_(maximum) {
        if (!std::isfinite(maximum) || maximum < 0) {
            throw std::invalid_argument("The price threshold must be finite and nonnegative");
        }
    }
    bool PricePerSquareMetreBelow::matches(const Apartment& apartment) const {
        return apartment.price_per_square_metre() < maximum_;
    }
    bool AllApartments::matches(const Apartment&) const { return true; }
}
