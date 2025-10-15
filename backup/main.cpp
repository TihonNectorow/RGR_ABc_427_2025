#include "header.h"
#include <dlfcn.h> // <-- ВАЖНО: подключаем для работы с библиотеками .so в Linux

// Функция для преобразования строки в команду меню
Command string_to_command(const string& cmd_str) {
    if (cmd_str == "encrypt") return Command::ENCRYPT;
    if (cmd_str == "decrypt") return Command::DECRYPT;
    if (cmd_str == "exit") return Command::EXIT;
    return Command::UNKNOWN;
}

// Определяем тип указателя на наши функции-обработчики.
// Это делает код чище, безопаснее и проще для чтения.
// Указатель на функцию, которая ничего не возвращает и принимает 
// (bool, const string&, const string&, const string&)
using CipherHandler = void (*)(bool, const string&, const string&, const string&);

// Основная логика шифрования/дешифрования
void handle_process(bool is_encrypt) {
    string mode_str = is_encrypt ? "шифрования" : "дешифрования";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Выберите способ ввода текста для " << mode_str << " ('console' или 'file'): ";
    string input_method;
    getline(cin, input_method);

    string data;
    string input_filename;

    if (input_method == "console") {
        cout << "Введите текст: ";
        getline(cin, data);
    } else if (input_method == "file") {
        cout << "Введите имя файла: ";
        getline(cin, input_filename);
        
        ifstream file(input_filename, ios::binary);
        if (!file) {
            throw runtime_error("Ошибка: не удалось открыть файл " + input_filename);
        }
        stringstream buffer;
        buffer << file.rdbuf();
        data = buffer.str();
        cout << "Данные из файла '" << input_filename << "' успешно загружены." << endl;
    } else {
        throw invalid_argument("Неверный способ ввода.");
    }
    
    cout << "Введите имя файла для сохранения результата: ";
    string output_filename;
    getline(cin, output_filename);
    
    // --- МОДИФИЦИРОВАННЫЙ БЛОК ДЛЯ ДИНАМИЧЕСКОЙ ЗАГРУЗКИ ---
    
    // Бесконечный цикл для выбора алгоритма. Выход из него - только после успешной обработки.
    while (true) {
        cout << "Выберите алгоритм (1-Афинный, 2-XTEA, 3-Рабин): ";
        int algo_choice = CorrectInput<int>("");

        const char* lib_name = nullptr;
        const char* func_name = nullptr;

        switch (algo_choice) {
            case 1:
                lib_name = "./libaffine.so"; // Путь к библиотеке
                func_name = "handle_affine";   // Имя функции в ней
                break;
            case 2:
                lib_name = "./libxtea.so";
                func_name = "handle_xtea";
                break;
            case 3:
                lib_name = "./librabin.so";
                func_name = "handle_rabin";
                break;
            default:
                cout << "!!! Неверный выбор алгоритма. Попробуйте снова." << endl;
                continue; // Возвращаемся к началу цикла выбора алгоритма
        }
        
        // Пытаемся открыть (загрузить) динамическую библиотеку
        // RTLD_LAZY: ленивая загрузка, символы разрешаются по мере необходимости
        void* handle = dlopen(lib_name, RTLD_LAZY);
        if (!handle) {
            // Если handle == nullptr, библиотека не найдена или не может быть открыта.
            cerr << "!!! ОШИБКА: Не удалось загрузить библиотеку '" << lib_name << "'." << endl;
            cerr << "!!! " << dlerror() << endl; // dlerror() возвращает текстовое описание ошибки
            cerr << "!!! Пожалуйста, убедитесь, что файл библиотеки скомпилирован и находится в той же папке, что и программа." << endl;
            continue; // Возвращаемся к выбору алгоритма
        }

        // Находим в загруженной библиотеке нужную функцию по имени
        // dlsym возвращает указатель на функцию (символ)
        CipherHandler handler_func = (CipherHandler)dlsym(handle, func_name);
        const char* dlsym_error = dlerror(); // Проверяем ошибки после dlsym
        if (dlsym_error) {
            dlclose(handle); // Важно закрыть библиотеку перед выходом
            throw runtime_error("Ошибка поиска функции в библиотеке: " + string(dlsym_error));
        }

        // Если все успешно, вызываем найденную функцию
        handler_func(is_encrypt, data, input_filename, output_filename);

        // Закрываем библиотеку, освобождая ресурсы
        dlclose(handle);
        
        break; // Выходим из цикла выбора алгоритма, так как все прошло успешно
    }
}


int main() {
    // Главный цикл программы
    while (true) {
        cout << "\n--- Главное меню ---" << endl;
        cout << "Доступные команды: encrypt, decrypt, exit" << endl;
        
        string cmd_str;
        cout << "Введите команду: ";
        cin >> cmd_str;

        Command choice = string_to_command(cmd_str);

        try {
            switch (choice) {
                case Command::ENCRYPT:
                    handle_process(true);
                    break;
                case Command::DECRYPT:
                    handle_process(false);
                    break;
                case Command::EXIT:
                    cout << "Выход из программы." << endl;
                    return 0;
                case Command::UNKNOWN:
                    cout << "!!! Неизвестная команда. Пожалуйста, попробуйте снова." << endl;
                    break;
            }
        } catch (const exception& e) {
            // Отлавливаем любые стандартные исключения (например, из библиотек)
            cerr << "\n!!! ПРОИЗОШЛА КРИТИЧЕСКАЯ ОШИБКА: " << e.what() << " !!!" << endl;
        }
    }
    return 0;
}
