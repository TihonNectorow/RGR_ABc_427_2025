#include "header.h"

// Абсолютный путь к директории с ключами
const string KEY_DIRECTORY = "/home/alexandr/Рабочий стол/RGR/keys/";

// --- Вспомогательные математические функции ---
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

bool is_prime(int64_t n) {
    if (n < 2) return false;
    if (n == 2 || n == 3) return true;
    if (n % 2 == 0 || n % 3 == 0) return false;
    int64_t d = n - 1;
    while (d % 2 == 0) d /= 2;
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

void generate_keys(int64_t& p, int64_t& q) {
    random_device rd;
    mt19937_64 gen(rd());
    uniform_int_distribution<int64_t> distrib(1000, 90000);
    do { p = distrib(gen); } while (p % 4 != 3 || !is_prime(p));
    do { q = distrib(gen); } while (q % 4 != 3 || !is_prime(q) || p == q);
}

// --- Основная функция-обработчик ---
extern "C" void handle_rabin(bool is_encrypt, const string& data, const string& input_filepath, const string& output_filepath) {
    cout << "--- Криптосистема Рабина ---" << endl;
    
    if (is_encrypt) {
        int64_t p = 0, q = 0;
        cout << "Сгенерировать ключи (p и q) автоматически? (y/n): ";
        char choice;
        cin >> choice;
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        if (choice == 'y' || choice == 'Y') {
            generate_keys(p, q);
            cout << "Сгенерированы простые числа: p = " << p << ", q = " << q << endl;
        } else {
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

        int64_t n = p * q;
        cout << "Открытый ключ n = p * q = " << n << endl;
        vector<int64_t> ciphertext;
        for (unsigned char m : data) {
            ciphertext.push_back((__int128)m * m % n);
        }

        ofstream out_file(output_filepath, ios::binary);
        if (!out_file) throw runtime_error("Ошибка открытия файла: " + output_filepath);
        for (int64_t val : ciphertext) {
            out_file.write(reinterpret_cast<const char*>(&val), sizeof(val));
        }
        out_file.close();
        cout << "Результат сохранен в файл: " << output_filepath << endl;

        // Сохранение ключа
        string base_output_filename = extract_filename(output_filepath);
        string key_filepath = KEY_DIRECTORY + "key_" + base_output_filename;
        ofstream key_file(key_filepath);
        if (key_file) {
            key_file << p << " " << q;
            cout << "Ключи p и q сохранены в файл: " << key_filepath << endl;
        } else {
            cerr << "!!! Ошибка: не удалось создать файл ключа " << key_filepath << endl;
        }

    } else { // РЕЖИМ ДЕШИФРОВАНИЯ
        string key_path_to_use;
        bool use_manual_input = false;
        int64_t p, q;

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
            p = CorrectInput<int64_t>("Введите ключ p: ");
            q = CorrectInput<int64_t>("Введите ключ q: ");
        } else {
            ifstream key_file(key_path_to_use);
            if (!key_file) throw runtime_error("Не удалось открыть файл ключа: " + key_path_to_use);
            if (!(key_file >> p >> q)) throw runtime_error("Ошибка чтения ключей из файла.");
            cout << "Ключи p=" << p << ", q=" << q << " успешно загружены из файла " << key_path_to_use << endl;
        }

        int64_t n = p * q;
        vector<int64_t> ciphertext;
        for (size_t i = 0; i + sizeof(int64_t) <= data.size(); i += sizeof(int64_t)) {
            int64_t val;
            memcpy(&val, data.c_str() + i, sizeof(int64_t));
            ciphertext.push_back(val);
        }
        
        int64_t yp, yq;
        extended_gcd(p, q, yp, yq);
        string decrypted_text;
        for (int64_t c : ciphertext) {
            int64_t mp = power(c, (p + 1) / 4, p);
            int64_t mq = power(c, (q + 1) / 4, q);
            int64_t r1 = ((__int128)yp * p % n * mq % n + (__int128)yq * q % n * mp % n) % n; if (r1 < 0) r1 += n;
            int64_t r2 = n - r1;
            int64_t r3 = ((__int128)yp * p % n * mq % n - (__int128)yq * q % n * mp % n) % n; if (r3 < 0) r3 += n;
            int64_t r4 = n - r3;
            
            if (r1 < 256) decrypted_text += static_cast<char>(r1);
            else if (r2 < 256) decrypted_text += static_cast<char>(r2);
            else if (r3 < 256) decrypted_text += static_cast<char>(r3);
            else if (r4 < 256) decrypted_text += static_cast<char>(r4);
            else { decrypted_text += '?'; }
        }
        
        ofstream out_file(output_filepath, ios::binary);
        if (!out_file) throw runtime_error("Ошибка открытия файла: " + output_filepath);
        out_file.write(decrypted_text.c_str(), decrypted_text.size());
        out_file.close();
        
        cout << "Дешифрование успешно завершено." << endl;
        cout << "   Результат сохранен в файл: " << output_filepath << endl;
    }
}
