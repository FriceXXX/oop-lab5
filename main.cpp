#include "tree.h"

#include <iostream>

int main() {
    ProductTree tree;
    tree.insert(Product("Kettle", "Kitchen", 75));
    tree.insert(Product("Notebook", "Office", 12));
    tree.insert(Product("Headphones", "Electronics", 120));
    tree.insert(Product("Lamp", "Home", 45));
    tree.insert(Product("Pen", "Office", 5));
    tree.insert(Product("Toaster", "Kitchen", 60));

    std::cout << "In-order traversal\n" << tree.select(AllProducts{});
    const PriceBelow criterion(75);
    const auto selection = tree.select(criterion);
    std::cout << "\nPrice below 75\n" << selection;
    tree.remove(Product(45));
    std::cout << "\nSame selection after removing price 45\n" << selection;
}
