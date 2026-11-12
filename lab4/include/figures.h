#ifndef LAB4_FIGURES_H
#define LAB4_FIGURES_H
#include <iosfwd>

namespace Geometry {
    class AbstractFigure {

    protected:
        AbstractFigure() = default;
        AbstractFigure(const AbstractFigure&) = default;
        AbstractFigure(AbstractFigure&&) noexcept = default;
        AbstractFigure& operator=(const AbstractFigure&) = default;
        AbstractFigure& operator=(AbstractFigure&&) noexcept = default;

        static void ensurePositiveNumber(double number, const std::string& errorMessage);

        virtual void print(std::ostream& os) const = 0;
        virtual void read(std::istream& in) = 0;
        [[nodiscard]] virtual double getMaxDimension() const = 0;

    public:
        virtual ~AbstractFigure() = default;

        [[nodiscard]] virtual double metric() const = 0;

        [[nodiscard]] virtual AbstractFigure* clone() const = 0;

        [[nodiscard]] virtual bool fitsInBox(double cubeVolume) const;

        explicit operator double() const;

        friend bool operator==(const AbstractFigure& a, const AbstractFigure& b);
        friend std::ostream& operator<<(std::ostream& os, const AbstractFigure& figure);
        friend std::istream& operator>>(std::istream& in, AbstractFigure& figure);
    };


    class Cube final : public AbstractFigure  {
        double edge{0.0};

    protected:
        void print(std::ostream& os) const override;
        void read(std::istream& in) override;
        [[nodiscard]] double getMaxDimension() const override;


    public:
        Cube() = default;
        explicit Cube(double edge);
        Cube(const Cube& other) = default;
        Cube(Cube&& other) noexcept = default;
        Cube& operator=(const Cube& other) = default;
        Cube& operator=(Cube&& other) noexcept = default;
        ~Cube() override = default;

        [[nodiscard]] AbstractFigure* clone() const override;
        [[nodiscard]] double metric() const override;
        [[nodiscard]] double getEdge() const;
    };


    class Sphere final : public AbstractFigure {
        double radius{0.0};

    protected:
        void print(std::ostream& os) const override;
        void read(std::istream& in) override;
        [[nodiscard]] double getMaxDimension() const override;


    public:
        Sphere() = default;
        explicit Sphere(double r);
        Sphere(const Sphere& other) = default;
        Sphere(Sphere&& other) noexcept = default;
        Sphere& operator=(const Sphere& other) = default;
        Sphere& operator=(Sphere&& other) noexcept = default;
        ~Sphere() override = default;

        [[nodiscard]] double metric() const override;
        [[nodiscard]] AbstractFigure* clone() const override;
        [[nodiscard]] double getRadius() const;
    };

    class Cone final : public AbstractFigure {
        double radius{0.0};
        double height{0.0};

    protected:
        void print(std::ostream& os) const override;
        void read(std::istream& in) override;
        [[nodiscard]] double getMaxDimension() const override;


    public:
        Cone() = default;
        explicit Cone(double r, double h);
        Cone(const Cone& other) = default;
        Cone(Cone&& other) noexcept = default;
        Cone& operator=(const Cone& other) = default;
        Cone& operator=(Cone&& other) noexcept = default;
        ~Cone() override = default;

        [[nodiscard]] AbstractFigure* clone() const override;
        [[nodiscard]] double metric() const override;
        [[nodiscard]] double slantHeight() const;
    };

    class FiguresCollection {
        static constexpr size_t INCREASE_COEFFICIENT = 2U;
        static constexpr size_t DEFAULT_CAPACITY = 32U;

        AbstractFigure** figures{nullptr};
        size_t size{0U};
        size_t capacity{0U};


        inline static bool sizeOverflow(size_t number, size_t mult);
        friend void swap(FiguresCollection& a, FiguresCollection& b) noexcept;

    public:
        explicit FiguresCollection(size_t size = 0U);
        FiguresCollection(const FiguresCollection& other);
        FiguresCollection(FiguresCollection&& other) noexcept;
        FiguresCollection& operator=(const FiguresCollection& other);
        FiguresCollection& operator=(FiguresCollection&& other) noexcept;
        ~FiguresCollection();

        [[nodiscard]] size_t getSize() const;
        [[nodiscard]] bool isEmpty() const;
        [[nodiscard]] double totalMetric() const;
        bool resize(size_t newSize);
        bool pushBack(AbstractFigure* figure);
        const AbstractFigure* operator[](size_t index) const;
        AbstractFigure* operator[](size_t index);
    };
}


#endif //LAB4_FIGURES_H