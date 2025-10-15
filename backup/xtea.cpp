#include "header.h"

// Шифрование одного 64-битного блока (v) с использованием 128-битного ключа (k)
void xtea_encrypt_block(uint32_t v[2], const uint32_t k[4]) {
    uint32_t v0 = v[0], v1 = v[1], sum = 0, delta = 0x9E3779B9;
    // 32 раунда (стандарт для XTEA)
    for (uint32_t i = 0; i < 32; i++) {
        v0 += (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + k[sum & 3]);
        sum += delta;
        v1 += (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + k[(sum >> 11) & 3]);
    }
    v[0] = v0; v[1] = v1;
}

// Дешифрование одного 64-битного блока. Операции выполняются в обратном порядке.
void xtea_decrypt_block(uint32_t v[2], const uint32_t k[4]) {
    uint32_t v0 = v[0], v1 = v[1], delta = 0x9E3779B9, sum = delta * 32;
    for (uint32_t i = 0; i < 32; i++) {
        v1 -= (((v0 << 4) ^ (v0 >> 5)) + v0) ^ (sum + k[(sum >> 11) & 3]);
        sum -= delta;
        v0 -= (((v1 << 4) ^ (v1 >> 5)) + v1) ^ (sum + k[sum & 3]);
    }
    v[0] = v0; v[1] = v1;
}


// Обертка extern "C" для динамической загрузки
extern "C" void handle_xtea(bool is_encrypt, const string& data, const string& input_filename, const string& output_filename) {
    cout << "--- Шифр XTEA ---" << endl;
    
    string key;
    if (is_encrypt) {
        cout << "Введите 16-символьный ключ (пароль): ";
        getline(cin, key);
    } else {
        cout << "Как получить ключ для дешифровки ('manual' или 'file'): ";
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
            getline(key_file, key);
            cout << "Ключ успешно загружен из файла." << endl;
        } else {
            cout << "Введите 16-символьный ключ (пароль): ";
            getline(cin, key);
        }
    }

    if (key.length() != 16) {
        throw invalid_argument("Ключ для XTEA должен состоять ровно из 16 символов.");
    }

    string processed_data = data;
    // Дополнение данных до размера, кратного 8 байтам (64 битам)
    if (is_encrypt) {
        char pad_len = 8 - (processed_data.length() % 8);
        for (int i = 0; i < pad_len; ++i) processed_data += pad_len;
    }

    uint32_t key_schedule[4];
    memcpy(key_schedule, key.c_str(), 16); // Копируем 16-байтный ключ в массив 4x uint32_t

    // Обработка данных поблочно (по 8 байт)
    for (size_t i = 0; i < processed_data.length(); i += 8) {
        uint32_t block[2];
        memcpy(block, &processed_data[i], 8);
        is_encrypt ? xtea_encrypt_block(block, key_schedule) : xtea_decrypt_block(block, key_schedule);
        memcpy(&processed_data[i], block, 8);
    }
    
    // Удаление дополнения после дешифровки
    if (!is_encrypt && !processed_data.empty()) {
        char pad_len = processed_data.back();
        if (pad_len > 0 && pad_len <= 8) {
            processed_data.resize(processed_data.length() - pad_len);
        }
    }

    ofstream output_file(output_filename, ios::binary);
    if (!output_file) {
        throw runtime_error("Не удалось создать файл для записи: " + output_filename);
    }
    output_file.write(processed_data.c_str(), processed_data.length());
    cout << (is_encrypt ? "Шифрование" : "Дешифрование") << " успешно завершено." << endl;
    cout << "Результат сохранен в файл: " << output_filename << endl;
    output_file.close();

    // Сохранение ключа в файл при шифровании
    if (is_encrypt) {
        string key_filename = output_filename + "_key";
        ofstream key_file(key_filename);
        if (key_file) {
            key_file << key;
            cout << "Ключ сохранен в файл: " << key_filename << endl;
        }
    }
}
