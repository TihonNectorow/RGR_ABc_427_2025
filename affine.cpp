#include "header.h"

// Абсолютный путь к директории с ключами
const string KEY_DIRECTORY = "/home/alexandr/Рабочий стол/RGR/keys/";

// --- Вспомогательные функции шифра ---
int modInverse(int a, int m) {
    a = a % m;
    for (int x = 1; x < m; x++) {
        if ((a * x) % m == 1) {
            return x;
        }
    }
    return -1;
}

string affine_encrypt(const string& text, int a, int b) {
    string result = "";
    for (char c : text) {
        if (isalpha(c)) {
            char base = isupper(c) ? 'A' : 'a';
            result += (char)((a * (c - base) + b) % 26 + base);
        } else {
            result += c;
        }
    }
    return result;
}

string affine_decrypt(const string& cipher, int a, int b) {
    string result = "";
    int a_inv = modInverse(a, 26);
    if (a_inv == -1) {
        throw runtime_error("Ключ 'a' не имеет обратного элемента по модулю 26.");
    }
    for (char c : cipher) {
        if (isalpha(c)) {
            char base = isupper(c) ? 'A' : 'a';
            int val = (c - base - b + 26) % 26;
            result += (char)(a_inv * val % 26 + base);
        } else {
            result += c;
        }
    }
    return result;
}

// --- Основная функция-обработчик ---
extern "C" void handle_affine(bool is_encrypt, const string& data, const string& input_filepath, const string& output_filepath) {
    cout << "--- Афинный шифр ---" << endl;
    int a, b;
    string result_data;

    if (is_encrypt) {
        a = CorrectInput<int>("Введите ключ 'a' (нечетное число, не равное 13): ");
        if (a % 2 == 0 || a == 13) throw invalid_argument("Ключ 'a' должен быть нечетным и не равным 13.");
        b = CorrectInput<int>("Введите ключ 'b' (сдвиг): ");
        result_data = affine_encrypt(data, a, b);
        cout << "Текст успешно зашифрован." << endl;
    } else { // РЕЖИМ ДЕШИФРОВАНИЯ
        string key_path_to_use;
        bool use_manual_input = false;

        string base_input_filename = extract_filename(input_filepath);
        if (!input_filepath.empty() && !base_input_filename.empty()) {
            string default_key_path = KEY_DIRECTORY + "key_" + base_input_filename;
            ifstream default_key_file(default_key_path);
            if (default_key_file.good()) {
                cout << "Найден ключ по умолчанию: " << default_key_path << endl;
                cout << "Использовать его? (y/n): ";
                char choice; 
                cin >> choice; 
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
                if (choice == 'y' || choice == 'Y') {
                    key_path_to_use = default_key_path;
                }
            }
        }

        if (key_path_to_use.empty()) {
            cout << "Как получить ключи? ('file' - указать путь, 'manual' - ввести в консоль): ";
            string key_source; 
            getline(cin, key_source);
            if (key_source == "file") {
                cout << "Введите ПОЛНЫЙ ПУТЬ до файла с ключом: ";
                getline(cin, key_path_to_use);
            } else {
                use_manual_input = true;
            }
        }

        if (use_manual_input) {
            a = CorrectInput<int>("Введите ключ 'a': ");
            b = CorrectInput<int>("Введите ключ 'b': ");
        } else {
            ifstream key_file(key_path_to_use);
            if (!key_file) throw runtime_error("Не удалось открыть файл ключа: " + key_path_to_use);
            if (!(key_file >> a >> b)) throw runtime_error("Ошибка чтения ключей из файла.");
            cout << "Ключи a=" << a << ", b=" << b << " успешно загружены из файла " << key_path_to_use << endl;
        }
        
        result_data = affine_decrypt(data, a, b);
        cout << "Текст успешно расшифрован." << endl;
    }

    // Запись результата в файл
    ofstream output_file(output_filepath, ios::binary);
    if (!output_file) throw runtime_error("Не удалось создать файл для записи: " + output_filepath);
    output_file.write(result_data.c_str(), result_data.length());
    cout << "Результат сохранен в файл: " << output_filepath << endl;
    output_file.close();

    // Сохранение ключа
    if (is_encrypt) {
        string base_output_filename = extract_filename(output_filepath);
        string key_filepath = KEY_DIRECTORY + "key_" + base_output_filename;
        ofstream key_file(key_filepath);
        if (key_file) {
            key_file << a << " " << b;
            cout << "Ключи сохранены в файл: " << key_filepath << endl;
        } else {
            cerr << "!!! Ошибка: не удалось создать файл ключа " << key_filepath << endl;
        }
    }
}
