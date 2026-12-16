#ifndef HISTORY_STACK_H
#define HISTORY_STACK_H

#include "umkm.h"

#include <iosfwd>
#include <string>

const int MAX_STACK = 100;

enum class ActionType { ADD, EDIT, DELETE };

struct HistoryAction {
    ActionType jenis = ActionType::ADD;
    Candidate sebelum;
    Candidate sesudah;
    int posisi = -1; // indeks node (0-based) pada list saat aksi
};

struct HistoryStack {
    HistoryAction data[MAX_STACK];
    int top = -1;
};

void initStack(HistoryStack& s);
bool isEmpty(const HistoryStack& s);
bool isFull(const HistoryStack& s);
bool push(HistoryStack& s, const HistoryAction& action, std::string& error);
bool pop(HistoryStack& s, HistoryAction& action, std::string& error);
bool peek(const HistoryStack& s, HistoryAction& action, std::string& error);
int stackSize(const HistoryStack& s);
void displayHistory(const HistoryStack& s, std::ostream& out);

// Membalik satu aksi (pop sudah dilakukan pemanggil) terhadap list.
// Mengembalikan true jika berhasil; error diisi bila gagal.
bool undoAction(Node*& head, Node*& tail, const HistoryAction& action, std::string& error);

const char* actionTypeName(ActionType t);

#endif
