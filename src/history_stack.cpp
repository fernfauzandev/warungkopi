#include "history_stack.h"

#include <iomanip>
#include <iostream>

const char* actionTypeName(ActionType t) {
    switch (t) {
    case ActionType::ADD: return "ADD";
    case ActionType::EDIT: return "EDIT";
    case ActionType::DELETE: return "DELETE";
    }
    return "UNKNOWN";
}

void initStack(HistoryStack& s) {
    s.top = -1;
}

bool isEmpty(const HistoryStack& s) {
    return s.top < 0;
}

bool isFull(const HistoryStack& s) {
    return s.top >= MAX_STACK - 1;
}

bool push(HistoryStack& s, const HistoryAction& action, std::string& error) {
    if (isFull(s)) {
        error = "Riwayat penuh (maks " + std::to_string(MAX_STACK) + " aksi). Aksi tidak dicatat.";
        return false;
    }
    s.top += 1;
    s.data[s.top] = action;
    error.clear();
    return true;
}

bool pop(HistoryStack& s, HistoryAction& action, std::string& error) {
    if (isEmpty(s)) {
        error = "Riwayat kosong, tidak ada aksi yang bisa di-undo.";
        return false;
    }
    action = s.data[s.top];
    s.top -= 1;
    error.clear();
    return true;
}

bool peek(const HistoryStack& s, HistoryAction& action, std::string& error) {
    if (isEmpty(s)) {
        error = "Riwayat kosong.";
        return false;
    }
    action = s.data[s.top];
    error.clear();
    return true;
}

int stackSize(const HistoryStack& s) {
    return s.top + 1;
}

void displayHistory(const HistoryStack& s, std::ostream& out) {
    if (isEmpty(s)) {
        out << "Riwayat kosong.\n";
        return;
    }
    out << "Riwayat aksi (terbaru -> terlama), total " << stackSize(s) << ":\n";
    out << std::left << std::setw(5) << "No" << std::setw(8) << "Aksi"
        << std::setw(10) << "ID" << std::setw(18) << "Nama"
        << "Pos\n";
    for (int i = s.top; i >= 0; --i) {
        const HistoryAction& a = s.data[i];
        const Candidate& c = (a.jenis == ActionType::DELETE) ? a.sebelum : a.sesudah;
        std::string id = c.id.empty() ? a.sebelum.id : c.id;
        std::string nama = c.namaUsaha.empty() ? a.sebelum.namaUsaha : c.namaUsaha;
        out << std::left << std::setw(5) << (s.top - i + 1)
            << std::setw(8) << actionTypeName(a.jenis)
            << std::setw(10) << id
            << std::setw(18) << nama
            << a.posisi << "\n";
    }
}


static bool insertAtPosition(Node*& head, Node*& tail, Node* node, int posisi) {
    if (node == nullptr) return false;
    node->next = nullptr;
    if (head == nullptr || posisi <= 0) {
        // sisip di kepala
        if (head == nullptr) {
            head = tail = node;
        } else {
            node->next = head;
            head = node;
        }
        // jika posisi < 0 diperlakukan sebagai kepala; caller sudah handle normal case
        if (tail == nullptr) tail = node;
        return true;
    }
    int idx = 0;
    Node* prev = head;
    while (prev->next != nullptr && idx < posisi - 1) {
        prev = prev->next;
        ++idx;
    }
    // sisip setelah prev; jika sudah di akhir, prev->next == nullptr
    node->next = prev->next;
    prev->next = node;
    if (node->next == nullptr) tail = node;
    return true;
}

static Node* detachById(Node*& head, Node*& tail, const std::string& id) {
    Node* cur = head;
    Node* prev = nullptr;
    while (cur != nullptr && cur->data.id != id) {
        prev = cur;
        cur = cur->next;
    }
    if (cur == nullptr) return nullptr;
    if (prev == nullptr) head = cur->next;
    else prev->next = cur->next;
    if (cur == tail) tail = prev;
    cur->next = nullptr;
    return cur;
}

bool undoAction(Node*& head, Node*& tail, const HistoryAction& action, std::string& error) {
    if (action.jenis == ActionType::ADD) {
        const std::string id = action.sesudah.id;
        Node* node = detachById(head, tail, id);
        if (node == nullptr) {
            error = "Undo ADD gagal: record tidak ditemukan: " + id;
            return false;
        }
        delete node;
        error.clear();
        return true;
    }

    if (action.jenis == ActionType::EDIT) {
        const std::string id = action.sesudah.id.empty() ? action.sebelum.id : action.sesudah.id;
        Node* node = findNodeById(head, id);
        if (node == nullptr) {
            error = "Undo EDIT gagal: record tidak ditemukan: " + id;
            return false;
        }
        Candidate restored = action.sebelum;
        restored.id = id; // jaga konsistensi ID
        restored = validateAndDerive(restored);
        node->data = restored;
        error.clear();
        return true;
    }

    if (action.jenis == ActionType::DELETE) {
        const std::string id = action.sebelum.id;
        if (id.empty()) {
            error = "Undo DELETE gagal: ID snapshot kosong.";
            return false;
        }
        if (findNodeById(head, id) != nullptr) {
            error = "Undo DELETE gagal: ID sudah ada: " + id;
            return false;
        }
        Candidate restored = validateAndDerive(action.sebelum);
        Node* node = createNode(restored);
        // posisi melebihi panjang list => sisipkan di akhir
        const int len = countNodes(head);
        int pos = action.posisi;
        if (pos < 0) pos = len;
        if (pos > len) pos = len;
        insertAtPosition(head, tail, node, pos);
        error.clear();
        return true;
    }

    error = "Jenis aksi tidak dikenal.";
    return false;
}
