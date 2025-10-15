#include "header.h"

// Абсолютный путь к директории с ключами
const string KEY_DIRECTORY = "/home/alexandr/Рабочий стол/RGR/keys/";

// --- Вспомогательные функции шифра ---
void xtea_encrypt_block(uint32_t v[2], const uint32_t k[4]) {
    uint32_t v0 = v[0], v1 = v[1], sum = 0, delta = 0x9E3779B9;
    for (uint32_t i = 0; i < 32; i++) {
        v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + k[sum & 3]);
        sum += delta;
        v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + k[(sum >> 11) & 3]);
    }
    v[0] = v0; v[1] = v1;
}

void xtea_decrypt_block(uint32_t v[2], const uint32_t k[4]) {
    uint32_t v0 = v[0], v1 = v[1], delta = 0x9E3779B9, sum = delta * 32;
    for (uint32_t i = 0; i < 32; i++) {
        v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + k[(sum >> 11) & 3]);
        sum -= delta;
        v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + k[sum & 3]);
    }
    v[0] = v0; v[1] = v1;
}

// --- Основная функция-обработчик ---
extern "C" void handle_xtea(bool is_encrypt, const string& data, const string& input_filepath, const string& output_filepath) {
    cout << "--- Шифр XTEA ---" << endl;
    string key;

    if (is_encrypt) {
        cout << "Введите 16-символьный ключ (пароль): ";
        getline(cin, key);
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
            cout << "Как получить ключ? ('file' - указать путь, 'manual' - ввести в консоль): ";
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
            cout << "Введите 16-символьный ключ (пароль): ";
            getline(cin, key);
        } else {
            ifstream key_file(key_path_to_use);
            if (!key_file) throw runtime_error("Не удалось открыть файл ключа: " + key_path_to_use);
            getline(key_file, key);
            cout << "Ключ успешно загружен из файла " << key_path_to_use << endl;
        }
    }

    if (key.length() != 16) {
        throw invalid_argument("Ключ для XTEA должен состоять ровно из 16 символов.");
    }

    string processed_data = data;
    if (is_encrypt) {
        char pad_len = 8 - (processed_data.length() % 8);
        if (pad_len != 8) { // Добавляем дополнение, только если оно нужно
             for (int i = 0; i < pad_len; ++i) processed_data += pad_len;
        }
    }

    uint32_t key_schedule[4];
    memcpy(key_schedule, key.c_str(), 16);

    for (size_t i = 0; i < processed_data.length(); i += 8) {
        uint32_t block[2];
        memcpy(block, &processed_data[i], 8);
        is_encrypt ? xtea_encrypt_block(block, key_schedule) : xtea_decrypt_block(block, key_schedule);
        memcpy(&processed_data[i], block, 8);
    }
    
    if (!is_encrypt && !processed_data.empty()) {
        char pad_len = processed_data.back();
        if (pad_len > 0 && pad_len <= 8) {
            // Проверяем, что все символы дополнения одинаковы
            bool is_padded = true;
            for(size_t i = processed_data.length() - pad_len; i < processed_data.length(); ++i) {
                if(processed_data[i] != pad_len) {
                    is_padded = false;
                    break;
                }
            }
            if(is_padded) {
                processed_data.resize(processed_data.length() - pad_len);
            }
        }
    }

    ofstream output_file(output_filepath, ios::binary);
    if (!output_file) throw runtime_error("Не удалось создать файл для записи: " + output_filepath);
    output_file.write(processed_data.c_str(), processed_data.length());
    cout << "Результат сохранен в файл: " << output_filepath << endl;
    output_file.close();

    // Сохранение ключа
    if (is_encrypt) {
        string base_output_filename = extract_filename(output_filepath);
        string key_filepath = KEY_DIRECTORY + "key_" + base_output_filename;
        ofstream key_file(key_filepath);
        if (key_file) {
            key_file << key;
            cout << "Ключ сохранен в файл: " << key_filepath << endl;
        } else {
             cerr << "!!! Ошибка: не удалось создать файл ключа " << key_filepath << endl;
        }
    }
}
