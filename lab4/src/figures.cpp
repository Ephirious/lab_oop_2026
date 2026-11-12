#include "../include/figures.h"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <istream>
#include <ostream>


void Geometry::AbstractFigure::ensurePositiveNumber(double number, const std::string& errorMessage) {
    constexpr double eps = 1e-7;
    if (number < eps) {
        throw std::invalid_argument(errorMessage);
    }
}

bool Geometry::AbstractFigure::fitsInBox(double cubeVolume) const {
    constexpr double epsilon = 1e-7;
    const double boxSide = std::cbrt(cubeVolume);
    return boxSide >= getMaxDimension() - epsilon;
}

Geometry::AbstractFigure::operator double() const {
    return metric();
}

bool Geometry::operator==(const AbstractFigure& a, const AbstractFigure& b) {
    constexpr double epsilon = 1e-7;
    return std::abs(a.metric() - b.metric()) < epsilon;
}

std::ostream &Geometry::operator<<(std::ostream& os, const Geometry::AbstractFigure& figure) {
    figure.print(os);
    return os;
}

std::istream &Geometry::operator>>(std::istream& in, Geometry::AbstractFigure& figure) {
    figure.read(in);
    return in;
}

void Geometry::Cube::print(std::ostream& os) const {
    os << "Cube: edge = " << edge << ", volume = " << metric();
}

void Geometry::Cube::read(std::istream& in) {
    double cubeEdge{0.0};
    in >> cubeEdge;
    ensurePositiveNumber(cubeEdge, "Cube's edge must be positive");
    edge = cubeEdge;
}

double Geometry::Cube::getMaxDimension() const {
    return edge;
}

Geometry::Cube::Cube(double edge) {
    ensurePositiveNumber(edge, "Cube's edge must be positive");
    this->edge = edge;
}

Geometry::AbstractFigure* Geometry::Cube::clone() const {
    return new Cube(*this);
}

double Geometry::Cube::metric() const {
    return edge * edge * edge;
}

double Geometry::Cube::getEdge() const {
    return edge;
}

void Geometry::Sphere::print(std::ostream& os) const {
    os << "Sphere: radius = " << radius << ", volume = " << metric();
}

void Geometry::Sphere::read(std::istream& in) {
    double r{0.0};
    in >> r;
    ensurePositiveNumber(r, "Sphere's radius must be positive");
    radius = r;
}

double Geometry::Sphere::getMaxDimension() const {
    return radius * 2.0;
}

Geometry::Sphere::Sphere(double r) {
    ensurePositiveNumber(r, "Sphere's radius must be positive");
    this->radius = r;
}

double Geometry::Sphere::metric() const {
    return radius * radius * radius * 4.0 * std::numbers::pi / 3.0;
}

Geometry::AbstractFigure* Geometry::Sphere::clone() const {
    return new Sphere(*this);
}

double Geometry::Sphere::getRadius() const {
    return radius;
}

void Geometry::Cone::print(std::ostream& os) const {
    os << "Cone: radius = " << radius << " height = " << height << ", volume = " << metric();
}

void Geometry::Cone::read(std::istream& in) {
    double r{0.0};
    double h{0.0};
    in >> r;
    ensurePositiveNumber(r, "Cone's radius must be positive");
    in >> h;
    ensurePositiveNumber(h, "Cone's height must be positive");
    radius = r;
    height = h;
}

double Geometry::Cone::getMaxDimension() const {
    return std::max(radius * 2.0, height);
}

Geometry::Cone::Cone(double r, double h) {
    ensurePositiveNumber(r, "Cone's radius must be positive");
    ensurePositiveNumber(h, "Cone's height must be positive");
    this->radius = r;
    this->height = h;
}

Geometry::AbstractFigure* Geometry::Cone::clone() const {
    return new Cone(*this);
}

double Geometry::Cone::metric() const {
    return std::numbers::pi * radius * radius * height / 3.0;
}

double Geometry::Cone::slantHeight() const {
    return std::sqrt(radius * radius + height * height);
}

bool Geometry::FiguresCollection::sizeOverflow(size_t number, size_t mult) {
    return number * mult < number;
}

void Geometry::swap(FiguresCollection& a, FiguresCollection& b) noexcept {
    std::swap(a.figures, b.figures);
    std::swap(a.size, b.size);
    std::swap(a.capacity, b.capacity);
}

Geometry::FiguresCollection::FiguresCollection(size_t size) {
    capacity = size <= DEFAULT_CAPACITY
                   ? DEFAULT_CAPACITY
                   : sizeOverflow(size, INCREASE_COEFFICIENT)
                         ? size
                         : size * INCREASE_COEFFICIENT;
    figures = new AbstractFigure *[capacity];
    std::fill(figures, figures + capacity, nullptr);
    this->size = size;
}

Geometry::FiguresCollection::FiguresCollection(const FiguresCollection& other)
    : figures(new AbstractFigure *[other.capacity]), size(other.size), capacity(other.capacity) {
    for (size_t i = 0U; i < size; ++i) {
        figures[i] = other.figures[i]->clone();
    }
}

Geometry::FiguresCollection::FiguresCollection(FiguresCollection&& other) noexcept {
    figures = other.figures;
    size = other.size;
    capacity = other.capacity;
    other.figures = nullptr;
    other.size = 0U;
    other.capacity = 0U;
}

Geometry::FiguresCollection &Geometry::FiguresCollection::operator=(const FiguresCollection& other) {
    FiguresCollection temp(other);
    swap(*this, temp);
    return *this;
}

Geometry::FiguresCollection &Geometry::FiguresCollection::operator=(FiguresCollection&& other) noexcept {
    if (this != &other) {
        delete[] figures;
        figures = other.figures;
        size = other.size;
        capacity = other.capacity;
        other.figures = nullptr;
        other.size = 0U;
        other.capacity = 0U;
    }
    return *this;
}

Geometry::FiguresCollection::~FiguresCollection() {
    for (size_t i = 0U; i < size; ++i) {
        delete figures[i];
    }
    delete[] figures;
    figures = nullptr;
    size = 0U;
    capacity = 0U;
}

bool Geometry::FiguresCollection::resize(size_t newSize) {
    if (newSize <= capacity) {
        size = newSize;
        return true;
    }
    size_t newCapacity = sizeOverflow(newSize, INCREASE_COEFFICIENT) ? newSize : newSize * INCREASE_COEFFICIENT;
    auto tempFigures = new AbstractFigure *[newCapacity];
    for (size_t i = 0U; i < size; ++i) {
        tempFigures[i] = figures[i];
    }
    for (size_t i = size; i < newCapacity; ++i) {
        tempFigures[i] = nullptr;
    }

    delete[] figures;
    figures = tempFigures;
    capacity = newCapacity;
    size = newSize;
    return true;
}

bool Geometry::FiguresCollection::pushBack(AbstractFigure* figure) {
    if (figure == nullptr) {
        return false;
    }
    if (size >= capacity) {
        resize(capacity + 1U);
    }
    figures[size++] = figure;
    return true;
}

size_t Geometry::FiguresCollection::getSize() const {
    return size;
}

bool Geometry::FiguresCollection::isEmpty() const {
    return size == 0U;
}

double Geometry::FiguresCollection::totalMetric() const {
    double total = 0.0;
    for (size_t i = 0U; i < size; ++i) {
        total += figures[i]->metric();
    }
    return total;
}

const Geometry::AbstractFigure* Geometry::FiguresCollection::operator[](size_t index) const {
    return figures[index];
}

Geometry::AbstractFigure* Geometry::FiguresCollection::operator[](size_t index) {
    return figures[index];
}
