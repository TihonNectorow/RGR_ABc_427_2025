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
#include <cstdlib> // Для system()

// Для создания директорий в Linux
#include <sys/stat.h>

using namespace std;

// Перечисление для команд в главном меню
enum class Command {
    ENCRYPT,
    DECRYPT,
    EXIT,
    UNKNOWN
};

// Шаблонная функция для безопасного ввода числовых данных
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

/**
 * @brief Извлекает имя файла из полного пути.
 * @param path Полный путь к файлу (например, "/home/user/file.txt").
 * @return string Имя файла (например, "file.txt").
 */
inline string extract_filename(const string& path) {
    size_t last_slash_pos = path.find_last_of("/");
    if (last_slash_pos != string::npos) {
        return path.substr(last_slash_pos + 1);
    }
    return path;
}


// Обертка для C-компоновки, чтобы избежать искажения имен функций
#ifdef __cplusplus
extern "C" {
#endif

// Объявления функций, которые экспортируются из динамических библиотек
void handle_affine(bool is_encrypt, const string& data, const string& input_filepath, const string& output_filepath);
void handle_rabin(bool is_encrypt, const string& data, const string& input_filepath, const string& output_filepath);
void handle_xtea(bool is_encrypt, const string& data, const string& input_filepath, const string& output_filepath);

#ifdef __cplusplus
}
#endif
