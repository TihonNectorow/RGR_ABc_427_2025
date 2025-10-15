#include "header.h"

// Нахождение модульного обратного элемента для 'a' по модулю 'm'
// Необходимо для дешифровки
int modInverse(int a, int m) {
    a = a % m;
    for (int x = 1; x < m; x++) {
        if ((a * x) % m == 1) {
            return x;
        }
    }
    return -1; // Обратный элемент не существует
}

// Шифрование афинным шифром: C = (a*P + b) mod 26
string affine_encrypt(const string& text, int a, int b) {
    string result = "";
    for (char c : text) {
        if (isalpha(c)) { // Шифруем только буквы
            char base = isupper(c) ? 'A' : 'a';
            result += (char)((a * (c - base) + b) % 26 + base);
        } else {
            result += c; // Остальные символы оставляем как есть
        }
    }
    return result;
}

// Дешифрование афинного шифра: P = a_inv * (C - b) mod 26
string affine_decrypt(const string& cipher, int a, int b) {
    string result = "";
    int a_inv = modInverse(a, 26);
    if (a_inv == -1) {
        throw runtime_error("Ключ 'a' не имеет обратного элемента по модулю 26.");
    }

    for (char c : cipher) {
        if (isalpha(c)) {
            char base = isupper(c) ? 'A' : 'a';
            // Добавляем 26, чтобы результат вычитания не был отрицательным
            int val = (c - base - b + 26) % 26;
            result += (char)(a_inv * val % 26 + base);
        } else {
            result += c;
        }
    }
    return result;
}

// Оборачиваем функцию-обработчик в extern "C".
// Это предотвращает "искажение" имени (name mangling) компилятором C++,
// что позволяет найти функцию в библиотеке по её простому имени "handle_affine".
extern "C" void handle_affine(bool is_encrypt, const string& data, const string& input_filename, const string& output_filename) {
    cout << "--- Афинный шифр ---" << endl;
    cout << "ВНИМАНИЕ: Этот шифр корректно работает только с английским алфавитом." << endl;
    
    int a, b;
    string result_data;

    if (is_encrypt) {
        a = CorrectInput<int>("Введите ключ 'a' (нечетное число, не равное 13): ");
        if (a % 2 == 0 || a == 13) {
            throw invalid_argument("Ключ 'a' должен быть нечетным и не равным 13.");
        }
        b = CorrectInput<int>("Введите ключ 'b' (сдвиг): ");
        result_data = affine_encrypt(data, a, b);
        cout << "Текст успешно зашифрован." << endl;
    } else {
        cout << "Как получить ключи для дешифровки ('manual' или 'file'): ";
        string key_source;
        getline(cin, key_source);

        if (key_source == "file") {
            if (input_filename.empty()) {
                throw runtime_error("Невозможно загрузить ключ из файла, так как исходные данные были введены из консоли.");
            }
            string key_filename = input_filename + "_key";
            ifstream key_file(key_filename);
            if (!key_file) {
                throw runtime_error("Не удалось открыть файл ключа: " + key_filename);
            }
            key_file >> a >> b;
            if (key_file.fail()) {
                 throw runtime_error("Ошибка чтения ключей из файла.");
            }
            cout << "Ключи a=" << a << ", b=" << b << " успешно загружены из файла." << endl;
        } else {
            a = CorrectInput<int>("Введите ключ 'a': ");
            b = CorrectInput<int>("Введите ключ 'b': ");
        }
        
        result_data = affine_decrypt(data, a, b);
        cout << "Текст успешно расшифрован." << endl;
    }

    // Запись результата в файл
    ofstream output_file(output_filename, ios::binary);
    if (!output_file) {
        throw runtime_error("Не удалось создать файл для записи: " + output_filename);
    }
    output_file.write(result_data.c_str(), result_data.length());
    cout << "Результат сохранен в файл: " << output_filename << endl;
    output_file.close();

    // Сохранение ключей в отдельный файл при шифровании
    if (is_encrypt) {
        string key_filename = output_filename + "_key";
        ofstream key_file(key_filename);
        if (key_file) {
            key_file << a << " " << b;
            cout << "Ключи (a и b) сохранены в файл: " << key_filename << endl;
        }
    }
}
