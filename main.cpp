#include "header.h"
#include <dlfcn.h> // Для работы с .so библиотеками


// Преобразует строковую команду в элемент перечисления
Command string_to_command(const string& cmd_str) {
    if (cmd_str == "encrypt") return Command::ENCRYPT;
    if (cmd_str == "decrypt") return Command::DECRYPT;
    if (cmd_str == "exit") return Command::EXIT;
    return Command::UNKNOWN;
}

// Псевдоним для типа указателя на наши функции-обработчики
using CipherHandler = void (*)(bool, const string&, const string&, const string&);

// Главная функция обработки (шифрование/дешифрование)
void handle_process(bool is_encrypt) {
    string mode_str = is_encrypt ? "шифрования" : "дешифрования";
    cin.ignore(numeric_limits<streamsize>::max(), '\n');

    cout << "Выберите способ ввода текста для " << mode_str << " ('console' или 'file'): ";
    string input_method;
    getline(cin, input_method);

    string data;
    string input_filepath;
    string output_filepath;

    if (input_method == "console") {
        cout << "Введите текст: ";
        getline(cin, data);
    } else if (input_method == "file") {
        cout << "Введите ПОЛНЫЙ ПУТЬ до исходного файла: ";
        getline(cin, input_filepath);

        ifstream file(input_filepath, ios::binary);
        if (!file) {
            throw runtime_error("Ошибка: не удалось открыть файл " + input_filepath);
        }
        stringstream buffer;
        buffer << file.rdbuf();
        data = buffer.str();
        cout << "Данные из файла '" << input_filepath << "' успешно загружены." << endl;
    } else {
        throw invalid_argument("Неверный способ ввода.");
    }
    
    cout << "Введите ПОЛНЫЙ ПУТЬ до файла (если файла с таким именем не будет, то такой файл будет создан) для сохранения результата: ";
    getline(cin, output_filepath);
    
    // Цикл выбора алгоритма
    while (true) {
        cout << "Выберите алгоритм (1-Афинный, 2-XTEA, 3-Рабин): ";
        int algo_choice = CorrectInput<int>("");

        const char* lib_name = nullptr;
        const char* func_name = nullptr;

        switch (algo_choice) {
            case 1: lib_name = "./libaffine.so"; func_name = "handle_affine"; break;
            case 2: lib_name = "./libxtea.so"; func_name = "handle_xtea"; break;
            case 3: lib_name = "./librabin.so"; func_name = "handle_rabin"; break;
            default:
                cout << "!!! Неверный выбор алгоритма. Попробуйте снова." << endl;
                continue;
        }
        
        void* handle = dlopen(lib_name, RTLD_LAZY);
        if (!handle) {
            cerr << "!!! ОШИБКА: Не удалось загрузить библиотеку '" << lib_name << "'." << endl;
            cerr << "!!! " << dlerror() << endl;
            continue;
        }

        CipherHandler handler_func = (CipherHandler)dlsym(handle, func_name);
        const char* dlsym_error = dlerror();
        if (dlsym_error) {
            dlclose(handle);
            throw runtime_error("Ошибка поиска функции в библиотеке: " + string(dlsym_error));
        }

        // Вызов функции из библиотеки
        handler_func(is_encrypt, data, input_filepath, output_filepath);
        dlclose(handle);
        break; // Выход из цикла при успешном выполнении
    }
}

int main() {
    // Создаем папку для ключей по абсолютному пути.
    // Флаг -p создаст все родительские директории, если их нет.
    system("mkdir -p '/home/alexandr/Рабочий стол/RGR/keys'");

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
                case Command::ENCRYPT: handle_process(true); break;
                case Command::DECRYPT: handle_process(false); break;
                case Command::EXIT: cout << "Выход из программы." << endl; return 0;
                case Command::UNKNOWN: cout << "!!! Неизвестная команда." << endl; break;
            }
        } catch (const exception& e) {
            cerr << "\n!!! ПРОИЗОШЛА КРИТИЧЕСКАЯ ОШИБКА: " << e.what() << " !!!" << endl;
        }
    }
    return 0;
}
