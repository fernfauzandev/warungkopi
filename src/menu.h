#ifndef MENU_H
#define MENU_H

#include "umkm.h"

#include <iostream>
#include <string>

// Hasil baca input aman (bukan assert; mudah diuji dengan std::istringstream).
enum class ReadStatus { OK, EOF_REACHED, INVALID };

// Pilihan menu: baris harus berupa bilangan bulat dalam [lo, hi].
ReadStatus readMenuChoice(std::istream& in, int lo, int hi, int& out);
// Baris teks tidak kosong (hasil sudah di-trim; dipakai untuk nama/kunci cari).
ReadStatus readNonEmptyLine(std::istream& in, std::string& out);
// Baris mentah (tanpa trim) untuk ID; spasi depan/belakang ditolak oleh menu.
ReadStatus readRawLine(std::istream& in, std::string& out);
// Bilangan desimal finite; bilangan kosong/teks/nan/inf ditolak.
ReadStatus readDoubleValue(std::istream& in, double& out);
// Bilangan bulat dalam rentang int; teks/kosong/di luar rentang ditolak.
ReadStatus readIntValue(std::istream& in, int& out);

bool fileExists(const std::string& path);

// Muat dengan replace-after-success: data aktif tidak berubah jika muat gagal.
bool loadDataFromPath(Node*& head, Node*& tail, const std::string& path, std::string& message);
// Prioritas data/umkm_saved.csv, fallback data/dataset_synthetic.csv.
bool loadDataAuto(Node*& head, Node*& tail, std::string& message);

void showMenu(std::ostream& out);
// Rantai nyata: main -> runMenu -> showRanking -> buildRanking -> computeAllScores.
void runMenu(Node*& head, Node*& tail,
             std::istream& in = std::cin, std::ostream& out = std::cout);

#endif
