#ifndef LAB5_CRITERION_HPP
#define LAB5_CRITERION_HPP
namespace Housing {
    class Apartment;
    class Criterion {
    public:
        virtual ~Criterion() = default;
        [[nodiscard]] virtual bool matches(const Apartment& apartment) const = 0;
    };
    class PricePerSquareMetreBelow final : public Criterion {
    public:
        explicit PricePerSquareMetreBelow(double maximum);
        [[nodiscard]] bool matches(const Apartment& apartment) const override;
    private:
        double maximum_;
    };
    class AllApartments final : public Criterion {
    public:
        [[nodiscard]] bool matches(const Apartment& apartment) const override;
    };
}
#endif
