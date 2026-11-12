#include <iostream>

#include "include/figures.h"
#include "include/application.h"

int main() {
    Geometry::FiguresCollection collection;

    while (auto figure = readFigure()) {
        collection.pushBack(figure);
    }

    // Демонстрация полиморфизма для std::ostream& operator<< для AbstractFigure
    /*
    Тестовые данные:
    1 3
    2 3
    3 3 4
    0

    Result:
    Figures (polymorphism demonstration):
    Cube: edge = 3, volume = 27
    Sphere: radius = 3, volume = 113.097
    Cone: radius = 3 height = 4, volume = 37.6991
    */
    std::cout << "Figures (polymorphism demonstration):\n";
    for (size_t i = 0U; i < collection.getSize(); ++i) {
        std::cout << *collection[i] << '\n';
    }

    // Вызов специальных методов через dynamic_cast
    std::cout << "dynamic_cast demonstration:\n";
    for (size_t i = 0U; i < collection.getSize(); ++i) {
        if (auto cube = dynamic_cast<Geometry::Cube *>(collection[i])) {
            std::cout << "Cube edge: " << cube->getEdge() << '\n';
        } else if (auto sphere = dynamic_cast<Geometry::Sphere *>(collection[i])) {
            std::cout << "Sphere radius: " << sphere->getRadius() << '\n';
        } else if (auto cone = dynamic_cast<Geometry::Cone *>(collection[i])) {
            std::cout << "Cone's slant height: " << cone->slantHeight() << '\n';
        }
    }

    Geometry::FiguresCollection copy = Geometry::FiguresCollection(collection);
    std::cout << "Source collection total metric: " << collection.totalMetric() << '\n'
            << "Copy collection total metric: " << copy.totalMetric() << '\n';

    

    return 0;
}
