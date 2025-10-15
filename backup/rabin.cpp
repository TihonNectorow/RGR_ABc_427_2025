#include "header.h"

// --- Вспомогательные функции для криптосистемы Рабина ---

// Модульное возведение в степень: (base^exp) % mod
// Использует __int128 для промежуточных вычислений, чтобы избежать переполнения.
int64_t power(int64_t base, int64_t exp, int64_t mod) {
    int64_t res = 1;
    base %= mod;
    while (exp > 0) {
        if (exp % 2 == 1) res = (__int128)res * base % mod;
        base = (__int128)base * base % mod;
        exp /= 2;
    }
    return res;
}

// Расширенный алгоритм Евклида для нахождения x и y: ax + by = gcd(a, b)
void extended_gcd(int64_t a, int64_t b, int64_t& x, int64_t& y) {
    if (a == 0) {
        x = 0;
        y = 1;
        return;
    }
    int64_t x1, y1;
    extended_gcd(b % a, a, x1, y1);
    x = y1 - (b / a) * x1;
    y = x1;
}

// Тест на простоту Миллера-Рабина
bool is_prime(int64_t n) {
    if (n < 2) return false;
    if (n == 2 || n == 3) return true;
    if (n % 2 == 0 || n % 3 == 0) return false;
    int64_t d = n - 1;
    while (d % 2 == 0) {
        d /= 2;
    }
    for (int64_t a : {2, 3, 5, 7, 11, 13, 17, 19, 23, 29, 31, 37}) {
        if (n == a) return true;
        if (power(a, d, n) != 1) {
            int64_t t = power(a, d, n);
            int64_t dt = d;
            bool prime = false;
            while (dt < n - 1) {
                if (t == n - 1) {prime = true; break;}
                t = (__int128)t * t % n;
                dt *= 2;
            }
            if (!prime) return false;
        }
    }
    return true;
}

// Генерация простых чисел p и q, удовлетворяющих условию p, q = 3 (mod 4)
void generate_keys(int64_t& p, int64_t& q) {
    random_device rd;
    mt19937_64 gen(rd());
    uniform_int_distribution<int64_t> distrib(1000, 90000);

    do {
        p = distrib(gen);
    } while (p % 4 != 3 || !is_prime(p));

    do {
        q = distrib(gen);
    } while (q % 4 != 3 || !is_prime(q) || p == q);
}

// Обертка extern "C" для динамической загрузки
extern "C" void handle_rabin(bool is_encrypt, const string& data, const string& input_filename, const string& output_filename) {
    if (is_encrypt) {
        // --- РЕЖИМ ШИФРОВАНИЯ ---
        int64_t p = 0, q = 0;

        cout << "Сгенерировать ключи (p и q) автоматически? (y/n): ";
        char choice;
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');

        if (choice == 'y' || choice == 'Y') {
            generate_keys(p, q);
            cout << "Сгенерированы простые числа: p = " << p << ", q = " << q << endl;
        } else {
            // Ручной ввод ключей с проверкой
            while (true) {
                p = CorrectInput<int64_t>("Введите простое число p (вида 4k+3): ");
                if (p % 4 == 3 && is_prime(p)) break;
                cout << "!!! Ошибка: p должно быть простым числом вида 4k+3." << endl;
            }
            while (true) {
                q = CorrectInput<int64_t>("Введите простое число q (вида 4k+3): ");
                if (q % 4 == 3 && is_prime(q) && p != q) break;
                cout << "!!! Ошибка: q должно быть простым числом вида 4k+3 и не равняться p." << endl;
            }
        }

        int64_t n = p * q; // Открытый ключ
        cout << "Открытый ключ n = p * q = " << n << endl;

        vector<int64_t> ciphertext;
        // Шифрование каждого байта: C = m^2 mod n
        for (unsigned char m : data) {
            ciphertext.push_back((__int128)m * m % n);
        }

        ofstream out_file(output_filename, ios::binary);
        if (!out_file) throw runtime_error("Ошибка: не удалось открыть файл для записи: " + output_filename);
        for (int64_t val : ciphertext) {
            out_file.write(reinterpret_cast<const char*>(&val), sizeof(val));
        }
        out_file.close();

        // Сохранение закрытых ключей p и q
        string key_filename = "key_" + output_filename;
        ofstream key_file(key_filename);
        if (!key_file) throw runtime_error("Ошибка: не удалось создать файл ключей: " + key_filename);
        key_file << p << " " << q;
        key_file.close();

        cout << "Шифрование успешно завершено." << endl;
        cout << "   Результат сохранен в файл: " << output_filename << endl;
        cout << "   Ключи для дешифровки сохранены в файл: " << key_filename << endl;

    } else {
        // --- РЕЖИМ ДЕШИФРОВАНИЯ ---
        string key_filename;
        cout << "Выберите способ получения ключа для дешифровки:" << endl;
        cout << "1. Автоматический поиск (key_ + имя зашифрованного файла)" << endl;
        cout << "2. Ввести имя файла с ключом вручную" << endl;
        
        int choice = CorrectInput<int>("Ваш выбор: ");

        if (choice == 1) {
            key_filename = "key_" + input_filename;
            cout << "Идет поиск ключа в файле: " << key_filename << endl;
        } else if (choice == 2) {
            cout << "Введите имя файла с ключами: ";
            getline(cin, key_filename);
        } else {
            throw invalid_argument("Неверный выбор.");
        }

        ifstream key_file(key_filename);
        if (!key_file) throw runtime_error("Ошибка: не удалось открыть файл ключей: " + key_filename);
        int64_t p, q;
        if (!(key_file >> p >> q)) throw runtime_error("Ошибка чтения ключей из файла " + key_filename);
        key_file.close();

        int64_t n = p * q;

        vector<int64_t> ciphertext;
        for (size_t i = 0; i + sizeof(int64_t) <= data.size(); i += sizeof(int64_t)) {
            int64_t val;
            memcpy(&val, data.c_str() + i, sizeof(int64_t));
            ciphertext.push_back(val);
        }
        
        // Решение системы сравнений с помощью Китайской теоремы об остатках
        int64_t yp, yq;
        extended_gcd(p, q, yp, yq);

        string decrypted_text;
        for (int64_t c : ciphertext) {
            // Вычисляем два квадратных корня по модулям p и q
            int64_t mp = power(c, (p + 1) / 4, p);
            int64_t mq = power(c, (q + 1) / 4, q);

            // Находим 4 возможных кандидата для исходного сообщения
            int64_t r1 = ((__int128)yp * p % n * mq % n + (__int128)yq * q % n * mp % n) % n;
            if (r1 < 0) r1 += n;
            int64_t r2 = n - r1;
            int64_t r3 = ((__int128)yp * p % n * mq % n - (__int128)yq * q % n * mp % n) % n;
            if (r3 < 0) r3 += n;
            int64_t r4 = n - r3;
            
            // Выбираем правильный корень (тот, который является ASCII-символом)
            if (r1 < 256) decrypted_text += static_cast<char>(r1);
            else if (r2 < 256) decrypted_text += static_cast<char>(r2);
            else if (r3 < 256) decrypted_text += static_cast<char>(r3);
            else if (r4 < 256) decrypted_text += static_cast<char>(r4);
            else {
                 decrypted_text += '?'; // Если не удалось найти подходящий символ
            }
        }
        
        ofstream out_file(output_filename, ios::binary);
        if (!out_file) throw runtime_error("Ошибка: не удалось открыть файл для записи: " + output_filename);
        out_file.write(decrypted_text.c_str(), decrypted_text.size());
        out_file.close();
        
        cout << "Дешифрование успешно завершено." << endl;
        cout << "   Результат сохранен в файл: " << output_filename << endl;
    }
}
