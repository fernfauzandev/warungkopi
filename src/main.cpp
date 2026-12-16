#include "menu.h"
#include "umkm.h"

#include <iostream>

int main() {
    Node* head = nullptr;
    Node* tail = nullptr;

    std::string message;
    loadDataAuto(head, tail, message); // prioritas saved, fallback dataset sintetis
    std::cout << message << "\n";

    runMenu(head, tail); // main -> runMenu -> showRanking -> buildRanking -> computeAllScores

    clearList(head, tail);
    return 0;
}
