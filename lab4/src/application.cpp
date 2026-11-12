#include <iostream>
#include "../include/application.h"


Geometry::AbstractFigure* readFigure() {
    std::size_t figureType = 0U;
    std::cout << "Choose figure type:\n"
            "1. Cube\n"
            "2. Sphere\n"
            "3. Cone\n"
            "0. Quit\n";
    std::cin >> figureType;
    switch (figureType) {
        case 1: {
            double edge{0.0};
            std::cout << "Write cube's edge: ";
            std::cin >> edge;
            return new Geometry::Cube(edge);
        }
        case 2: {
            double radius{0.0};
            std::cout << "Write sphere's radius: ";
            std::cin >> radius;
            return new Geometry::Sphere(radius);
        }
        case 3: {
            double radius{0.0};
            double height{0.0};
            std::cout << "Write cone's radius: ";
            std::cin >> radius;
            std::cout << "Write cone's height: ";
            std::cin >> height;
            return new Geometry::Cone(radius, height);
        }
        default:
            return nullptr;
    }
}
