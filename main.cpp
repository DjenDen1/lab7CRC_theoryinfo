#include <iostream>
#include <vector>
#include <iomanip>
#include <cstdint>
#include <string>

using namespace std;

uint8_t  CRC_WIDTH;
uint32_t CRC_POLY;
uint32_t CRC_INIT;
uint32_t CRC_XOROUT;
bool     REFLECT_IN;
bool     REFLECT_OUT;

vector<uint32_t> crc_table(256);

uint32_t reflect(uint32_t value, int bits) {
    uint32_t reflected = 0;
    for (int i = 0; i < bits; i++) {
        if (value & (1u << i)) {
            reflected |= (1u << (bits - 1 - i));
        }
    }
    return reflected;
}

void setup_variant(int variant) {
    switch (variant) {
        case 1: case 4:
            CRC_WIDTH = 8;
            CRC_POLY  = 0x31;
            CRC_INIT  = 0x00;
            CRC_XOROUT = 0x00;
            REFLECT_IN = false;
            REFLECT_OUT = false;
            break;

        case 2: case 5:
            CRC_WIDTH = 16;
            CRC_POLY  = 0x8005;
            CRC_INIT  = 0x0000;
            CRC_XOROUT = 0x0000;
            REFLECT_IN = true;
            REFLECT_OUT = true;
            break;

        case 3: case 6:
            CRC_WIDTH = 32;
            CRC_POLY  = 0x04C11DB7;
            CRC_INIT  = 0x00000000;
            CRC_XOROUT = 0x00000000;
            REFLECT_IN = true;
            REFLECT_OUT = true;
            break;

        case 7: case 10:
            CRC_WIDTH = 8;
            CRC_POLY  = 0x31;
            CRC_INIT  = 0xFF;
            CRC_XOROUT = 0x00;  // Согласно таблице - "инверсия результата" нет
            REFLECT_IN = false;
            REFLECT_OUT = false;
            break;

        case 8: case 11:
            CRC_WIDTH = 16;
            CRC_POLY  = 0x8005;
            CRC_INIT  = 0xFFFF;
            CRC_XOROUT = 0x0000;  // Согласно таблице - "инверсия результата" нет
            REFLECT_IN = true;
            REFLECT_OUT = true;
            break;

        case 9: case 12:
            CRC_WIDTH = 32;
            CRC_POLY  = 0x04C11DB7;
            CRC_INIT  = 0xFFFFFFFF;
            CRC_XOROUT = 0x00000000;  // Согласно таблице - "инверсия результата" нет
            REFLECT_IN = true;
            REFLECT_OUT = true;
            break;

        case 15:
            CRC_WIDTH = 32;
            CRC_POLY  = 0x8001801B;
            CRC_INIT  = 0x00000000;
            CRC_XOROUT = 0xFFFFFFFF;
            REFLECT_IN = true;
            REFLECT_OUT = true;
            break;

        case 17:  // CRC-32/BZIP2
            CRC_WIDTH = 32;
            CRC_POLY  = 0x04C11DB7;
            CRC_INIT  = 0xFFFFFFFF;
            CRC_XOROUT = 0xFFFFFFFF;
            REFLECT_IN = false;
            REFLECT_OUT = false;
            break;

        case 18:  // CRC-32/MPEG-2
            CRC_WIDTH = 32;
            CRC_POLY  = 0x04C11DB7;
            CRC_INIT  = 0xFFFFFFFF;
            CRC_XOROUT = 0x00000000;
            REFLECT_IN = false;
            REFLECT_OUT = false;
            break;

        case 19:  // CRC-32C (Castagnoli)
            CRC_WIDTH = 32;
            CRC_POLY  = 0x1EDC6F41;
            CRC_INIT  = 0xFFFFFFFF;
            CRC_XOROUT = 0xFFFFFFFF;
            REFLECT_IN = true;
            REFLECT_OUT = true;
            break;

        default:
            cout << "Ошибка: неверный вариант\n";
            exit(1);
    }
}

uint32_t crc_bitwise(const string& msg) {
    uint32_t crc = CRC_INIT;
    
    uint32_t mask;
    if (CRC_WIDTH == 8) mask = 0xFF;
    else if (CRC_WIDTH == 16) mask = 0xFFFF;
    else mask = 0xFFFFFFFF;
    
    uint32_t poly = CRC_POLY;
    
    // Для отраженных алгоритмов полином тоже нужно отразить
    if (REFLECT_IN) {
        poly = reflect(poly, CRC_WIDTH);
    }

    for (unsigned char c : msg) {
        uint8_t data = c;
        
        if (REFLECT_IN) {
            // Для отраженного алгоритма
            data = reflect(data, 8);
            crc ^= data;
            
            for (int i = 0; i < 8; i++) {
                if (crc & 1) {
                    crc = (crc >> 1) ^ poly;
                } else {
                    crc >>= 1;
                }
            }
        } else {
            // Для неотраженного алгоритма
            crc ^= (uint32_t)data << (CRC_WIDTH - 8);
            
            for (int i = 0; i < 8; i++) {
                if (crc & (1u << (CRC_WIDTH - 1))) {
                    crc = (crc << 1) ^ poly;
                } else {
                    crc <<= 1;
                }
                crc &= mask;
            }
        }
    }
    
    // Отражаем вывод, если нужно
    if (REFLECT_OUT && !REFLECT_IN) {
        crc = reflect(crc, CRC_WIDTH);
    }
    
    // Применяем XOROUT
    crc ^= CRC_XOROUT;
    
    return crc & mask;
}

void generate_table() {
    uint32_t mask;
    if (CRC_WIDTH == 8) mask = 0xFF;
    else if (CRC_WIDTH == 16) mask = 0xFFFF;
    else mask = 0xFFFFFFFF;
    
    uint32_t poly = CRC_POLY;
    
    // Для отраженных алгоритмов полином тоже нужно отразить
    if (REFLECT_IN) {
        poly = reflect(poly, CRC_WIDTH);
    }
    
    for (int i = 0; i < 256; i++) {
        uint32_t crc;
        
        if (REFLECT_IN) {
            // Для отраженного алгоритма
            crc = i;
            
            for (int j = 0; j < 8; j++) {
                if (crc & 1) {
                    crc = (crc >> 1) ^ poly;
                } else {
                    crc >>= 1;
                }
            }
        } else {
            // Для неотраженного алгоритма
            crc = (uint32_t)i << (CRC_WIDTH - 8);
            
            for (int j = 0; j < 8; j++) {
                if (crc & (1u << (CRC_WIDTH - 1))) {
                    crc = (crc << 1) ^ poly;
                } else {
                    crc <<= 1;
                }
                crc &= mask;
            }
        }
        
        crc_table[i] = crc;
    }
}

uint32_t crc_table_method(const string& msg) {
    uint32_t crc = CRC_INIT;
    uint32_t mask;
    if (CRC_WIDTH == 8) mask = 0xFF;
    else if (CRC_WIDTH == 16) mask = 0xFFFF;
    else mask = 0xFFFFFFFF;
    
    for (unsigned char c : msg) {
        uint8_t data = c;
        uint8_t index;
        
        if (REFLECT_IN) {
            // Для отраженного алгоритма
            data = reflect(data, 8);
            index = (crc ^ data) & 0xFF;
            crc = (crc >> 8) ^ crc_table[index];
        } else {
            // Для неотраженного алгоритма
            index = ((crc >> (CRC_WIDTH - 8)) ^ data) & 0xFF;
            crc = (crc << 8) ^ crc_table[index];
            crc &= mask;
        }
    }
    
    // Отражаем вывод, если нужно
    if (REFLECT_OUT && !REFLECT_IN) {
        crc = reflect(crc, CRC_WIDTH);
    }
    
    // Применяем XOROUT
    crc ^= CRC_XOROUT;
    
    return crc & mask;
}

int main() {
    int variant;
    string message;

    cout << "Введите номер варианта (1-12, 15, 17-19): ";
    cin >> variant;
    cin.ignore();

    setup_variant(variant);

    cout << "Введите сообщение: ";
    getline(cin, message);

    generate_table();

    uint32_t crc1 = crc_bitwise(message);
    uint32_t crc2 = crc_table_method(message);

    cout << "\n===== ПАРАМЕТРЫ CRC =====\n";
    cout << "Разрядность: CRC-" << (int)CRC_WIDTH << endl;
    cout << "Полином: 0x" << hex << uppercase << CRC_POLY << dec << endl;
    cout << "Начальное значение: 0x" << hex << uppercase << CRC_INIT << dec << endl;
    cout << "XorOut: 0x" << hex << uppercase << CRC_XOROUT << dec << endl;
    cout << "Отражение ввода: " << (REFLECT_IN ? "да" : "нет") << endl;
    cout << "Отражение вывода: " << (REFLECT_OUT ? "да" : "нет") << endl;

    cout << "\n===== РЕЗУЛЬТАТ =====\n";
    cout << "CRC (побитовый): 0x"
         << hex << uppercase << setw(CRC_WIDTH / 4) << setfill('0') << crc1 << dec << endl;
    cout << "CRC (табличный): 0x"
         << hex << uppercase << setw(CRC_WIDTH / 4) << setfill('0') << crc2 << dec << endl;

    if (crc1 == crc2)
        cout << "\nРезультаты совпадают\n";
    else {
        cout << "\nОшибка: результаты различаются\n";
        cout << "Разница: 0x" << hex << uppercase << (crc1 ^ crc2) << dec << endl;
    }
    
    return 0;
}