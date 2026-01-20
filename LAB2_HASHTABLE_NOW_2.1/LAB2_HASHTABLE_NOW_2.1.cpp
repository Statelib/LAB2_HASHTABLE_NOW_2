/*
 * ХЕШ-ТАБЛИЦА С ОТКРЫТЫМ ХЕШИРОВАНИЕМ (МЕТОД ЦЕПОЧЕК)
 
 *
 * ОПИСАНИЕ:
 * Программа реализует хеш-таблицу с использованием метода открытого
 * хеширования (chaining). При возникновении коллизий элементы
 * объединяются в связные списки.
 *
 * ФОРМАТ КЛЮЧА: цББББц
 * ц - цифра от 0 до 9
 * Б - заглавная буква латиницы A-Z
 * Пример: 1ABCD2, 5XYZW9
 *
 * ОСНОВНЫЕ ПАРАМЕТРЫ:
 * - Размер таблицы: 1500 сегментов
 * - Максимальная длина цепочки: 10 элементов
 * - Максимальный коэффициент заполнения: 75%
 * =====================================================================
 */

#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <regex>
#include <iomanip>
#include <unordered_set>
#include <ctime>

 // Для поддержки русского языка в Windows
#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;


const int TABLE_SIZE = 1500;           // Количество сегментов в таблице
const int MAX_CHAIN_LENGTH = 10;       // Максимальная длина цепочки коллизий
const double MAX_LOAD_FACTOR = 0.75;   // Критический коэффициент заполнения (75%)


/*
 * HashNode - узел связного списка для хранения элементов
 *
 * При коллизии (когда два ключа попадают в один сегмент),
 * элементы объединяются в связный список через указатель next
 *
 * Пример цепочки:
 * table[156] → [key1|value1|next] → [key2|value2|next] → [key3|value3|NULL]
 */
struct HashNode {
    string key;          // Ключ элемента (формат: цББББц)
    string value;        // Значение элемента
    HashNode* next;      // Указатель на следующий элемент в цепочке

    // Конструктор - инициализирует узел
    HashNode(string k, string v) : key(k), value(v), next(nullptr) {}
};


class HashTable {
private:
    // -----------------------------------------------------------------
    // ПРИВАТНЫЕ ПОЛЯ
    // -----------------------------------------------------------------

    vector<HashNode*> table;        // Массив указателей на головы связных списков
    int size;                        // Размер таблицы (количество сегментов)
    int elementCount;                // Текущее количество элементов в таблице
    int maxChainLength;              // Максимальная длина цепочки коллизий
    bool overflowWarningShown;       // Флаг: было ли показано предупреждение о переполнении

    // -----------------------------------------------------------------
    // ХЕШ-ФУНКЦИЯ
    // -----------------------------------------------------------------

    /*
     * hashFunction - вычисляет индекс сегмента для ключа
     *
     * Принцип работы:
     * 1. Берем каждый символ ключа
     * 2. Умножаем на определенный вес
     * 3. Суммируем все значения
     * 4. Берем остаток от деления на размер таблицы (mod size)
     *
     * Пример для ключа "1ABCD2":
     * hash = (1*100) + (0*7) + (1*14) + (2*21) + (3*28) + (2*13) = 100+0+14+42+84+26 = 266
     * index = 266 % 1500 = 266
     *
     * Элемент будет помещен в сегмент 266
     */
    int hashFunction(const string& key) {
        if (key.length() != 6) return 0;  // Проверка длины ключа

        int hash = 0;

        // Первая цифра (вес × 100)
        hash += (key[0] - '0') * 100;

        // Четыре буквы (позиционные веса)
        for (int i = 1; i <= 4; i++) {
            hash += (key[i] - 'A') * (i * 7);
        }

        // Последняя цифра (вес × 13)
        hash += (key[5] - '0') * 13;

        // Возвращаем индекс сегмента (0 до size-1)
        return hash % size;
    }

 

    /*
     * validateKey - проверяет формат ключа
     *
     * Использует регулярное выражение для проверки:
     * ^[0-9]      - начинается с цифры
     * [A-Z]{4}    - четыре заглавные буквы
     * [0-9]$      - заканчивается цифрой
     *
     * Правильные ключи: 1ABCD2, 5XYZW9, 0AAAA0
     * Неправильные ключи: 1abcd2, ABCDE, 123456
     */
    bool validateKey(const string& key) {
        regex pattern("^[0-9][A-Z]{4}[0-9]$");
        return regex_match(key, pattern);
    }

    

    /*
     * getChainLength - вычисляет длину цепочки в сегменте
     *
     * Проходит по связному списку и считает элементы
     *
     * Пример:
     * table[156] → [A] → [B] → [C] → NULL
     * Длина = 3
     */
    int getChainLength(int index) {
        int count = 0;
        HashNode* current = table[index];

        // Проходим по всей цепочке
        while (current != nullptr) {
            count++;
            current = current->next;
        }

        return count;
    }

    /*
     * updateMaxChainLength - обновляет максимальную длину цепочки
     *
     * Проходит по всем сегментам и находит самую длинную цепочку
     * Используется для контроля производительности
     */
    void updateMaxChainLength() {
        maxChainLength = 0;

        for (int i = 0; i < size; i++) {
            int chainLen = getChainLength(i);
            if (chainLen > maxChainLength) {
                maxChainLength = chainLen;
            }
        }
    }


    /*
     * checkOverflow - проверяет состояние заполненности таблицы
     *
     * Три уровня контроля:
     * 1. Критическое (100%): таблица полностью заполнена
     * 2. Предупреждение (75%): высокая загрузка
     * 3. Длинные цепочки (>10): много коллизий в одном сегменте
     *
     * Коэффициент заполнения (load factor) = количество элементов / размер таблицы
     * Пример: 1200 элементов / 1500 сегментов = 0.8 (80%)
     */
    bool checkOverflow() {
        double loadFactor = (double)elementCount / size;

        // УРОВЕНЬ 1: Критическое переполнение (100% и выше)
        if (loadFactor >= 1.0) {
            cout << "\n КРИТИЧЕСКОЕ ПЕРЕПОЛНЕНИЕ ТАБЛИЦЫ " << endl;
            cout << "Коэффициент заполнения: " << fixed << setprecision(2) << loadFactor << endl;
            cout << "Элементов: " << elementCount << " / Сегментов: " << size << endl;
            return true;
        }

        // УРОВЕНЬ 2: Предупреждение о высокой загрузке (75%)
        if (loadFactor >= MAX_LOAD_FACTOR && !overflowWarningShown) {
            cout << "\nПРЕДУПРЕЖДЕНИЕ: Высокая загрузка таблицы!" << endl;
            cout << "Коэффициент заполнения: " << fixed << setprecision(2) << loadFactor << endl;
            cout << "Рекомендуется экспортировать данные и создать таблицу большего размера." << endl;
            overflowWarningShown = true;
        }

        // УРОВЕНЬ 3: Проверка длины цепочек
        if (maxChainLength > MAX_CHAIN_LENGTH) {
            cout << "\nПРЕДУПРЕЖДЕНИЕ: Обнаружена длинная цепочка коллизий!" << endl;
            cout << "Максимальная длина цепочки: " << maxChainLength << endl;
            cout << "Это может замедлить операции поиска и удаления." << endl;
        }

        return false;
    }

public:
  
    /*
     * HashTable - создает пустую хеш-таблицу
     *
     * Инициализирует:
     * - Массив из TABLE_SIZE сегментов
     * - Все указатели устанавливает в nullptr (пустые сегменты)
     * - Счетчики элементов в 0
     */
    HashTable() : size(TABLE_SIZE), elementCount(0), maxChainLength(0), overflowWarningShown(false) {
        table.resize(size, nullptr);  // Создаем массив из 1500 пустых сегментов
        cout << "Хеш-таблица создана с " << size << " сегментами" << endl;
        cout << "Максимальная вместимость (75%): " << (int)(size * MAX_LOAD_FACTOR) << " элементов" << endl;
    }


    /*
     * ~HashTable - очищает память при удалении объекта
     *
     * Проходит по всем сегментам и удаляет все элементы связных списков
     * Важно! Без деструктора будет утечка памяти
     */
    ~HashTable() {
        for (int i = 0; i < size; i++) {
            HashNode* current = table[i];

            // Удаляем все элементы цепочки
            while (current != nullptr) {
                HashNode* temp = current;
                current = current->next;
                delete temp;  // Освобождаем память
            }
        }
    }

    /*
     * insert - добавляет элемент в хеш-таблицу
     *
     * Алгоритм:
     * 1. Проверяем формат ключа
     * 2. Проверяем переполнение таблицы
     * 3. Вычисляем индекс сегмента через хеш-функцию
     * 4. Проверяем, есть ли уже такой ключ (обновляем значение)
     * 5. Добавляем новый элемент в НАЧАЛО цепочки
     *
     * Пример добавления:
     * До:  table[156] → [A] → [B] → NULL
     * После: table[156] → [NEW] → [A] → [B] → NULL
     */
    bool insert(const string& key, const string& value) {
        // ШАГ 1: Проверка формата ключа
        if (!validateKey(key)) {
            cout << "Ошибка: неверный формат ключа! Формат: цББББц (например, 1ABCD2)" << endl;
            return false;
        }

        // ШАГ 2: Проверка критического переполнения
        if ((double)elementCount / size >= 1.0) {
            cout << "\nОШИБКА: Таблица переполнена!" << endl;
            cout << "Невозможно добавить новый элемент." << endl;
            cout << "Удалите существующие элементы или экспортируйте данные." << endl;
            return false;
        }

        // ШАГ 3: Вычисляем индекс сегмента
        int index = hashFunction(key);

        // ШАГ 4: Проверяем, существует ли уже такой ключ
        HashNode* current = table[index];
        while (current != nullptr) {
            if (current->key == key) {
                // Ключ найден - обновляем значение
                cout << "Ключ уже существует. Обновление значения." << endl;
                current->value = value;
                return true;
            }
            current = current->next;
        }

        // ШАГ 5: Проверяем длину цепочки (предупреждение)
        int currentChainLength = getChainLength(index);
        if (currentChainLength >= MAX_CHAIN_LENGTH) {
            cout << "\nВНИМАНИЕ: Сегмент " << index << " имеет " << currentChainLength << " элементов!" << endl;
            cout << "Добавление элемента может замедлить операции в этом сегменте." << endl;
        }

        // ШАГ 6: Создаем новый узел и добавляем в НАЧАЛО цепочки
        HashNode* newNode = new HashNode(key, value);
        newNode->next = table[index];  // Новый узел указывает на старую голову
        table[index] = newNode;        // Новый узел становится головой списка
        elementCount++;                // Увеличиваем счетчик элементов

        // ШАГ 7: Обновляем максимальную длину цепочки
        if (currentChainLength + 1 > maxChainLength) {
            maxChainLength = currentChainLength + 1;
        }

        cout << "Элемент добавлен в сегмент " << index << " (длина цепочки: " << (currentChainLength + 1) << ")" << endl;

        // ШАГ 8: Проверяем переполнение после вставки
        checkOverflow();

        return true;
    }


    /*
     * search - ищет элемент по ключу
     *
     * Алгоритм:
     * 1. Проверяем формат ключа
     * 2. Вычисляем индекс сегмента через хеш-функцию
     * 3. Проходим по цепочке в этом сегменте
     * 4. Сравниваем ключи
     *
     * Сложность: O(1) в среднем, O(n) в худшем случае
     * где n - длина цепочки коллизий
     */
    string search(const string& key) {
        // ШАГ 1: Проверка формата
        if (!validateKey(key)) {
            return "Ошибка: неверный формат ключа!";
        }

        // ШАГ 2: Вычисляем индекс сегмента
        int index = hashFunction(key);
        HashNode* current = table[index];
        int position = 0;

        // ШАГ 3: Ищем в цепочке
        while (current != nullptr) {
            if (current->key == key) {
                // Элемент найден!
                cout << "(найдено в сегменте " << index << ", позиция в цепочке: " << position << ")" << endl;
                return current->value;
            }
            current = current->next;
            position++;
        }

        // Элемент не найден
        return "Ключ не найден";
    }


    /*
     * viewSegment - выводит все элементы одного сегмента
     *
     * Показывает содержимое связного списка в указанном сегменте
     * Глобальный индекс вычисляется как сумма всех элементов
     * в предыдущих сегментах
     */
    void viewSegment(int segmentIndex) {
        // Проверка корректности индекса
        if (segmentIndex < 0 || segmentIndex >= size) {
            cout << "Ошибка: неверный номер сегмента! (0-" << size - 1 << ")" << endl;
            return;
        }

        cout << "\n=== Сегмент " << segmentIndex << " ===" << endl;
        HashNode* current = table[segmentIndex];

        if (current == nullptr) {
            cout << "Сегмент пуст" << endl;
            return;
        }

        // Вычисляем глобальный индекс первого элемента
        // Это сумма всех элементов в предыдущих сегментах
        int globalIndex = 0;
        for (int i = 0; i < segmentIndex; i++) {
            HashNode* temp = table[i];
            while (temp != nullptr) {
                globalIndex++;
                temp = temp->next;
            }
        }

        // Выводим элементы цепочки
        int position = 0;
        while (current != nullptr) {
            cout << "  [" << globalIndex << "] " << current->key
                << " -> " << current->value << endl;
            current = current->next;
            position++;
            globalIndex++;
        }

        cout << "Длина цепочки: " << position << endl;

        // Предупреждение о длинной цепочке
        if (position > MAX_CHAIN_LENGTH / 2) {
            cout << "ВНИМАНИЕ: длинная цепочка коллизий!" << endl;
        }
    }

    /*
     * viewAll - выводит все непустые сегменты таблицы
     *
     * Проходит по всем 1500 сегментам и выводит только те,
     * которые содержат элементы
     */
    void viewAll() {
        cout << "\n=== СОДЕРЖИМОЕ ХЕШ-ТАБЛИЦЫ ===" << endl;

        int displayedSegments = 0;
        int globalIndex = 0;  // Глобальный порядковый номер элемента

        // Проходим по всем сегментам
        for (int i = 0; i < size; i++) {
            if (table[i] != nullptr) {
                // Выводим заголовок сегмента
                cout << "\nСЕГМЕНТ " << i;

                int chainLen = getChainLength(i);
                cout << " (элементов: " << chainLen << ")";

                // Предупреждение о длинной цепочке
                if (chainLen > MAX_CHAIN_LENGTH / 2) {
                    cout << " [!]";
                }
                cout << endl;

                // Выводим элементы цепочки
                HashNode* current = table[i];
                int position = 0;
                while (current != nullptr) {
                    cout << "  [" << globalIndex << "] " << current->key
                        << " -> " << current->value << endl;
                    current = current->next;
                    position++;
                    globalIndex++;
                }

                displayedSegments++;
            }
        }

        // Итоговая статистика
        if (displayedSegments == 0) {
            cout << "Таблица пуста" << endl;
        }
        else {
            cout << "\n==============================" << endl;
            cout << "Непустых сегментов: " << displayedSegments << endl;
            cout << "Всего элементов: " << elementCount << endl;
            cout << "==============================" << endl;
        }
        cout << endl;
    }


    /*
     * remove - удаляет элемент и перехеширует коллизионные элементы
     * Пример:
     * До:  table[156] → [A] → [B] → [C] → NULL
     * Удаляем B
     * После перехеш: table[156] → [A] → NULL
     *                table[200] → [C] → NULL (C переместился!)
     */
    bool remove(const string& key) {
        // ШАГ 1: Проверка формата
        if (!validateKey(key)) {
            cout << "Ошибка: неверный формат ключа!" << endl;
            return false;
        }

        // ШАГ 2: Вычисляем индекс сегмента
        int index = hashFunction(key);
        HashNode* current = table[index];
        HashNode* prev = nullptr;

        // ШАГ 3: Ищем элемент для удаления
        while (current != nullptr && current->key != key) {
            prev = current;
            current = current->next;
        }

        // Элемент не найден
        if (current == nullptr) {
            cout << "Ключ не найден" << endl;
            return false;
        }

        // ШАГ 4: Удаляем элемент из цепочки
        if (prev == nullptr) {
            // Удаляемый элемент - голова списка
            table[index] = current->next;
        }
        else {
            // Удаляемый элемент - в середине или конце
            prev->next = current->next;
        }

        delete current;  // Освобождаем память
        elementCount--;

        cout << "Элемент с ключом " << key << " удален из сегмента " << index << endl;

        // ШАГ 5: Собираем оставшиеся элементы для перехеширования
        vector<pair<string, string>> toReinsert;
        current = table[index];

        while (current != nullptr) {
            toReinsert.push_back({ current->key, current->value });
            HashNode* temp = current;
            current = current->next;
            delete temp;
            elementCount--;
        }

        table[index] = nullptr;  // Очищаем сегмент

        // ШАГ 6: Перехеширование - повторная вставка элементов
        if (!toReinsert.empty()) {
            cout << "Перехеширование коллизионных элементов:" << endl;
        }

        for (auto& p : toReinsert) {
            int newIndex = hashFunction(p.first);
            HashNode* newNode = new HashNode(p.first, p.second);
            newNode->next = table[newIndex];
            table[newIndex] = newNode;
            elementCount++;

            if (newIndex != index) {
                cout << "  Элемент " << p.first << " перемещен из сегмента "
                    << index << " в сегмент " << newIndex << endl;
            }
            else {
                cout << "  Элемент " << p.first << " остался в сегменте " << index << endl;
            }
        }

        // ШАГ 7: Обновляем статистику
        updateMaxChainLength();
        overflowWarningShown = false;  // Сброс флага после удаления

        return true;
    }

    

    int getSize() const {
        return size;
    }

    int getElementCount() const {
        return elementCount;
    }

   
    /*
     * exportToCSV - сохраняет данные в CSV файл для Excel
     *
     * Формат файла:
     * Сегмент;Количество элементов;Ключи
     * 0;2;1ABCD2, 5XYZW9
     * 1;0;
     * 2;1;3QWER7
     */
    bool exportToCSV(const string& filename) {
        ofstream file(filename);

        if (!file.is_open()) {
            cout << "Ошибка: не удалось открыть файл для записи!" << endl;
            return false;
        }

        // Заголовки столбцов
        file << "Сегмент;Количество элементов;Ключи" << endl;

        // Данные по каждому сегменту
        for (int i = 0; i < size; i++) {
            int count = 0;
            string keys = "";
            HashNode* current = table[i];

            // Собираем данные сегмента
            while (current != nullptr) {
                count++;
                if (!keys.empty()) keys += ", ";
                keys += current->key;
                current = current->next;
            }

            file << i << ";" << count << ";" << keys << endl;
        }

        file.close();
        cout << "Данные успешно выгружены в файл: " << filename << endl;
        cout << "Файл можно открыть в Excel для построения гистограммы." << endl;
        return true;
    }


 
    bool exportStatistics(const string& filename) {
        ofstream file(filename);

        if (!file.is_open()) {
            cout << "Ошибка: не удалось открыть файл для записи!" << endl;
            return false;
        }

        int totalElements = 0;
        int emptySegments = 0;
        int maxChain = 0;
        vector<int> chainLengths(size, 0);

        file << "========== СТАТИСТИКА ХЕШ-ТАБЛИЦЫ ==========" << endl;
        file << "Размер таблицы: " << size << " сегментов" << endl;

        // Сбор статистики
        for (int i = 0; i < size; i++) {
            int count = 0;
            HashNode* current = table[i];

            while (current != nullptr) {
                count++;
                totalElements++;
                current = current->next;
            }

            chainLengths[i] = count;

            if (count == 0) {
                emptySegments++;
            }

            if (count > maxChain) {
                maxChain = count;
            }
        }

        // Вывод непустых сегментов (ASCII-визуализация)
        file << "\nРаспределение элементов (непустые сегменты):\n" << endl;
        int displayCount = 0;
        for (int i = 0; i < size && displayCount < 100; i++) {
            if (chainLengths[i] > 0) {
                file << "Сегмент " << setw(4) << i << ": ";

                // Рисуем гистограмму символами
                for (int j = 0; j < chainLengths[i]; j++) {
                    file << "█";
                }
                file << " (" << chainLengths[i] << ")";
                if (chainLengths[i] > MAX_CHAIN_LENGTH) {
                    file << " [!ПЕРЕПОЛНЕНИЕ!]";
                }
                file << endl;
                displayCount++;
            }
        }

        if (totalElements > displayCount) {
            file << "\n... (показаны первые " << displayCount << " непустых сегментов)" << endl;
        }

        double loadFactor = (double)totalElements / size;

        file << "\n ОБЩАЯ СТАТИСТИКА " << endl;
        file << "Всего элементов: " << totalElements << endl;
        file << "Занятых сегментов: " << (size - emptySegments) << endl;
        file << "Пустых сегментов: " << emptySegments << endl;
        file << "Максимальная длина цепочки: " << maxChain << endl;
        file << "Коэффициент заполнения: "
            << fixed << setprecision(4) << loadFactor;

        if (loadFactor >= 1.0) {
            file << " [КРИТИЧЕСКОЕ ПЕРЕПОЛНЕНИЕ!]" << endl;
        }
        else if (loadFactor >= MAX_LOAD_FACTOR) {
            file << " [ПРЕДУПРЕЖДЕНИЕ: высокая загрузка]" << endl;
        }
        else {
            file << " [OK]" << endl;
        }

        if (totalElements > 0) {
            file << "Средняя длина цепочки (для непустых): "
                << fixed << setprecision(2)
                << (double)totalElements / (size - emptySegments) << endl;
        }

        file << "\n========== АНАЛИЗ ПЕРЕПОЛНЕНИЯ ==========" << endl;
        file << "Максимально рекомендуемая загрузка: " << (MAX_LOAD_FACTOR * 100) << "%" << endl;
        file << "Текущая загрузка: " << (loadFactor * 100) << "%" << endl;
        file << "Свободно места: " << (size - totalElements) << " элементов" << endl;

        if (maxChain > MAX_CHAIN_LENGTH) {
            file << "\nВНИМАНИЕ: Обнаружены длинные цепочки коллизий!" << endl;
            file << "Рекомендуется улучшить хеш-функцию или увеличить размер таблицы." << endl;
        }

        file.close();
        cout << "Статистика выгружена в файл: " << filename << endl;
        return true;
    }


    /*
     * showStatistics - выводит статистику в консоль
     */
    void showStatistics() {
        int totalElements = 0;
        int emptySegments = 0;
        int maxChain = 0;

        for (int i = 0; i < size; i++) {
            int count = 0;
            HashNode* current = table[i];

            while (current != nullptr) {
                count++;
                totalElements++;
                current = current->next;
            }

            if (count == 0) {
                emptySegments++;
            }

            if (count > maxChain) {
                maxChain = count;
            }
        }

        double loadFactor = (double)totalElements / size;

        cout << "\n СТАТИСТИКА " << endl;
        cout << "Размер таблицы: " << size << " сегментов" << endl;
        cout << "Всего элементов: " << totalElements << " / " << size << endl;
        cout << "Занятых сегментов: " << (size - emptySegments) << endl;
        cout << "Пустых сегментов: " << emptySegments << endl;
        cout << "Максимальная длина цепочки: " << maxChain;
        if (maxChain > MAX_CHAIN_LENGTH) {
            cout << " [ПРЕВЫШЕН ЛИМИТ]";
        }
        cout << endl;

        cout << "Коэффициент заполнения: "
            << fixed << setprecision(4) << loadFactor << " (" << (loadFactor * 100) << "%)";

        if (loadFactor >= 1.0) {
            cout << " [КРИТИЧЕСКОЕ]" << endl;
        }
        else if (loadFactor >= MAX_LOAD_FACTOR) {
            cout << " [ВЫСОКИЙ]" << endl;
        }
        else {
            cout << " [OK]" << endl;
        }

        if (totalElements > 0) {
            cout << "Средняя длина цепочки (для непустых): "
                << fixed << setprecision(2)
                << (double)totalElements / (size - emptySegments) << endl;
        }

        cout << "Свободно места: " << (size - totalElements) << " элементов" << endl;
        cout << "==================" << endl;

        if (loadFactor >= MAX_LOAD_FACTOR) {
            cout << "\nРЕКОМЕНДАЦИЯ: Рассмотрите возможность экспорта данных" << endl;
            cout << "и создания таблицы большего размера." << endl;
        }
    }


    /*
     * clear - полностью очищает таблицу
     *
     * Удаляет все элементы и освобождает память
     */
    void clear() {
        cout << "\nВы уверены, что хотите очистить всю таблицу? (y/n): ";
        char confirm;
        cin >> confirm;

        if (confirm == 'y' || confirm == 'Y') {
            // Проходим по всем сегментам
            for (int i = 0; i < size; i++) {
                HashNode* current = table[i];

                // Удаляем все элементы цепочки
                while (current != nullptr) {
                    HashNode* temp = current;
                    current = current->next;
                    delete temp;
                }
                table[i] = nullptr;
            }

            // Сбрасываем счетчики
            elementCount = 0;
            maxChainLength = 0;
            overflowWarningShown = false;

            cout << "Таблица полностью очищена." << endl;
        }
        else {
            cout << "Операция отменена." << endl;
        }
    }
};


/*
 * printMenu - выводит главное меню программы
 */
void printMenu() {
    cout << "\n МЕНЮ " << endl;
    cout << "1. Добавить элемент" << endl;
    cout << "2. Найти элемент по ключу" << endl;
    cout << "3. Просмотреть сегмент по номеру" << endl;
    cout << "4. Просмотреть всю таблицу" << endl;
    cout << "5. Удалить элемент" << endl;
    cout << "6. Показать статистику" << endl;
    cout << "7. Выгрузить в CSV для Excel" << endl;
    cout << "8. Выгрузить статистику в файл" << endl;
    cout << "9. Очистить таблицу" << endl;
    cout << "10. Сгенерировать 1125 тестовых элементов" << endl;
    cout << "0. Выход" << endl;
    cout << "Выбор: ";
}
string generateKey() {
    string key;

    key += char('0' + rand() % 10);      // первая цифра

    for (int i = 0; i < 4; i++) {         // 4 буквы
        key += char('A' + rand() % 26);
    }

    key += char('0' + rand() % 10);      // последняя цифра

    return key;
}
void generateAndInsert(HashTable& ht, int count = 1125) {
    srand(time(nullptr));

    unordered_set<string> usedKeys;
    int added = 0;

    while (added < count) {
        string key = generateKey();

        if (usedKeys.count(key)) continue;

        string value = "Value_" + to_string(added + 1);

        if (ht.insert(key, value)) {
            usedKeys.insert(key);
            added++;
        }
    }

    cout << "\nУСПЕШНО СГЕНЕРИРОВАНО " << added << " ЭЛЕМЕНТОВ\n";
}


int main() {
    // Установка кодировки для корректного отображения русского языка в Windows
#ifdef _WIN32
    SetConsoleCP(1251);         // Кодировка ввода (кириллица)
    SetConsoleOutputCP(1251);   // Кодировка вывода (кириллица)
#endif

    // Создание хеш-таблицы
    HashTable ht;

    // Переменные для работы с меню
    int choice;
    string key, value, filename;
    int segment;

    // Приветствие
    cout << "\n ХЕШ-ТАБЛИЦА С ОТКРЫТЫМ ХЕШИРОВАНИЕМ " << endl;
    cout << "Формат ключа: цББББц (например: 1ABCD2)" << endl;
    cout << "Размер: " << TABLE_SIZE << " сегментов" << endl;
    cout << "Максимальная загрузка: " << (int)(MAX_LOAD_FACTOR * 100) << "%" << endl;
    
    // Главный цикл программы
    do {
        printMenu();
        cin >> choice;

        switch (choice) {
            // 1. Добавление элемента
        case 1:
            cout << "\nВведите ключ (формат: цББББц, например 1ABCD2): ";
            cin >> key;
            cout << "Введите значение: ";
            cin.ignore();  // Очистка буфера ввода
            getline(cin, value);
            ht.insert(key, value);
            break;

            // 2. Поиск элемента
        case 2:
            cout << "\nВведите ключ для поиска: ";
            cin >> key;
            cout << "Результат: " << ht.search(key) << endl;
            break;

            // 3. Просмотр сегмента
        case 3:
            cout << "\nВведите номер сегмента (0-" << ht.getSize() - 1 << "): ";
            cin >> segment;
            ht.viewSegment(segment);
            break;

            // 4. Просмотр всей таблицы
        case 4:
            ht.viewAll();
            break;

            // 5. Удаление элемента
        case 5:
            cout << "\nВведите ключ для удаления: ";
            cin >> key;
            ht.remove(key);
            break;

            // 6. Статистика
        case 6:
            ht.showStatistics();
            break;

            // 7. Экспорт в CSV
        case 7:
            cout << "\nВведите имя CSV файла (например, hash_data.csv): ";
            cin >> filename;
            ht.exportToCSV(filename);
            cout << "\nИнструкция для Excel:" << endl;
            cout << "1. Откройте файл в Excel" << endl;
            cout << "2. Выделите столбцы 'Сегмент' и 'Количество элементов'" << endl;
            cout << "3. Вставка -> Диаграммы -> Гистограмма/Столбчатая" << endl;
            break;

            // 8. Экспорт статистики
        case 8:
            cout << "\nВведите имя файла статистики (например, stats.txt): ";
            cin >> filename;
            ht.exportStatistics(filename);
            break;

            // 9. Очистка таблицы
        case 9:
            ht.clear();
            break;

        case 10:
            generateAndInsert(ht, 1125);
            break;
            // 0. Выход
        case 0:
            cout << "\nВыход из программы. До свидания!" << endl;
            break;

            // Неверный выбор
        default:
            cout << "\nОшибка: неверный выбор! Попробуйте снова." << endl;
        }
    } while (choice != 0);

    return 0;
}