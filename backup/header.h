#pragma once

#include <iostream>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <limits>
#include <cstdint>
#include <cstring>
#include <random>
#include <chrono>

using namespace std;

enum class Command {
    ENCRYPT,
    DECRYPT,
    EXIT,
    UNKNOWN
};

template<typename T>
T CorrectInput(const string& prompt) {
    T value;
    cout << prompt;
    while (!(cin >> value)) {
        cout << "!!! Ошибка ввода. Пожалуйста, введите корректное число." << endl;
        cin.clear();
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        cout << prompt;
    }
    cin.ignore(numeric_limits<streamsize>::max(), '\n');
    return value;
}

// --- ИСПРАВЛЕННЫЙ БЛОК ---
// Эта конструкция гарантирует, что для C++ компилятора
// все функции внутри будут объявлены с C-компоновкой.
#ifdef __cplusplus
extern "C" {
#endif

// Объявления функций, которые будут экспортированы из библиотек
void handle_affine(bool is_encrypt, const string& data, const string& input_filename, const string& output_filename);
void handle_rabin(bool is_encrypt, const string& data, const string& input_filename, const string& output_filename);
void handle_xtea(bool is_encrypt, const string& data, const string& input_filename, const string& output_filename);

#ifdef __cplusplus
}
#endif

