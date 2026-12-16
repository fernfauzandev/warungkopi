#include "history_stack.h"
#include "menu.h"
#include "umkm.h"

#include <iostream>

int main() {
    Node* head = nullptr;
    Node* tail = nullptr;
    HistoryStack history;
    initStack(history);

    std::string message;
    loadDataAuto(head, tail, history, message); // prioritas saved, fallback dataset sintetis
    std::cout << message << "\n";

    runMenu(head, tail, history); // main -> runMenu -> showRanking -> buildRanking -> computeAllScores

    clearList(head, tail);
    return 0;
}
