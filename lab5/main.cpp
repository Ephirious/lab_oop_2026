#include "apartment.hpp"
#include "criterion.hpp"
#include "tree.hpp"

#include <iomanip>
#include <iostream>

int main() {
    using namespace Housing;
    std::cout << std::setprecision(6);
    {
        Tree tree;
        tree.insert(Apartment("Aviatsionnaya_10", 60, 9'000'000));
        tree.insert(Apartment("Volokolamskoe_5", 40, 4'000'000));
        tree.insert(Apartment("Leningradsky_7", 80, 16'000'000));
        tree.insert(Apartment("Panfilova_3", 30, 2'400'000));
        tree.insert(Apartment("Dubosekovskaya_4", 50, 6'000'000));
        tree.insert(Apartment("Sokol_2", 70, 8'400'000));

        std::cout << "In-order traversal:\n" << tree.traverse();
        std::cout << "Reverse traversal:\n" << tree.traverse(true);
        const PricePerSquareMetreBelow criterion(130'000);
        auto selection = tree.select(criterion);
        std::cout << "Price per square metre < 130000:\n" << selection;
        tree.erase(Apartment(40));
        std::cout << "After erasing the apartment with area 40:\n" << selection;
        std::cout << "Tree size: " << tree.size() << "; height: " << tree.height() << '\n';
    }
    std::cout << "Live apartments after tree destruction: " << Apartment::live_count() << '\n';
}
