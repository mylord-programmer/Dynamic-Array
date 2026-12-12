#include <iostream>
#include <string>
#include <utility>
#include "Array.h"

int main() {
    // Ёмкость 2, поэтому третья вставка гарантированно расширит буфер.
    Array<int> numbers(2);
    numbers.insert(10);
    numbers.insert(30);
    numbers.insert(1, 20);
    numbers[2] = 40;
    numbers.remove(0);

    std::cout << "Forward: ";
    for (auto it = numbers.iterator(); it.hasNext(); it.next()) {
        std::cout << it.get() << ' ';
    }
    std::cout << '\n';

    std::cout << "Reverse: ";
    for (auto it = numbers.reverseIterator(); it.hasNext(); it.next()) {
        std::cout << it.get() << ' ';
    }
    std::cout << '\n';

    Array<std::string> words(1);
    words.insert("first string");
    words.insert("second string");
    words.insert(1, "middle string");

    Array<std::string> copy = words;
    copy[0] = "changed copy";
    Array<std::string> moved = std::move(copy);

    std::cout << "Original: " << words[0] << '\n';
    std::cout << "Moved: " << moved[0] << '\n';
    std::cout << "Moved-from size: " << copy.size() << '\n';
    return 0;
}