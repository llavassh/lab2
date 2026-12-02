#include "DynamicArray.hpp"
#include "Person.hpp"
#include "CompositeKey.hpp"
#include "PersonSearchService.hpp"
#include "Benchmark.hpp"
#include "CsvIO.hpp"
#include <iostream>
#include <string>
#include <cstdlib>
#include <limits>

#ifdef _WIN32
#include <windows.h>
#endif

static int ReadInt(const char* prompt) {
    for (;;) {
        std::string text;
        std::cout << prompt;
        if (!std::getline(std::cin, text)) return std::numeric_limits<int>::min();
        char* end = nullptr;
        const long value = std::strtol(text.c_str(), &end, 10);
        if (end != text.c_str() && *end == '\0' &&
            value >= -2147483647L - 1L && value <= 2147483647L)
            return static_cast<int>(value);
        std::cout << "Введите целое число.\n";
    }
}

static std::string ReadText(const char* prompt) {
    std::string text;
    std::cout << prompt;
    std::getline(std::cin, text);
    return text;
}

static void AddSampleData(DynamicArray<Person>& people) {
    people.Resize(0);
    people.Add(Person(1, "Иван", "Иванов", 2003));
    people.Add(Person(2, "Мария", "Петрова", 2004));
    people.Add(Person(3, "Пётр", "Иванов", 2002));
    people.Add(Person(4, "Анна", "Сидорова", 2005));
    people.Add(Person(5, "Иван", "Петров", 2003));
    people.Add(Person(6, "Олег", "Смирнов", 2001));
    people.Add(Person(7, "Мария", "Иванова", 2004));
}

static void PrintPeople(const DynamicArray<Person>& people) {
    std::cout << "\nID\tИмя\tФамилия\tГод рождения\n";
    for (std::size_t i = 0; i < people.GetSize(); ++i) {
        const Person& p = people[i];
        std::cout << p.GetId() << '\t' << p.GetFirstName() << '\t' << p.GetLastName() << '\t' << p.GetBirthYear() << '\n';
    }
    std::cout << "Всего записей: " << people.GetSize() << "\n";
}

static void PrintResults(const PersonSearchService& search, const DynamicArray<std::size_t>& positions) {
    std::cout << "\nРезультаты (позиций: " << positions.GetSize() << "):\n";
    for (std::size_t i = 0; i < positions.GetSize(); ++i) {
        const Person& p = search.GetPerson(positions[i]);
        std::cout << "#" << positions[i] << " | " << p.GetId() << " | " << p.GetFirstName()
                  << ' ' << p.GetLastName() << " | " << p.GetBirthYear() << '\n';
    }
}

static void PrintBenchmark(const DynamicArray<BenchmarkResult>& results) {
    std::cout << "\nПорядок\tN\tПостроение BST, мс\tБалансировка, мс\tСортировка+индекс, мс\tПоиск BST, мс\tПоиск balanced BST, мс\tБинарный поиск, мс\n";
    for (std::size_t i = 0; i < results.GetSize(); ++i) {
        const BenchmarkResult& row = results[i];
        std::cout << row.inputOrder << '\t' << row.elementCount << '\t'
                  << row.treeBuildMilliseconds << '\t' << row.treeBalanceMilliseconds << '\t'
                  << row.sortedSequenceBuildMilliseconds << '\t' << row.treeSearchMilliseconds << '\t'
                  << row.balancedTreeSearchMilliseconds << '\t' << row.binarySearchMilliseconds << '\n';
    }
}

int main() {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif
    DynamicArray<Person> people;
    AddSampleData(people);
    PersonSearchService search(people);
    bool running = true;

    while (running) {
        std::cout << "\n========== Лабораторная работа №2 =========="
                  << "\n1. Показать исходные данные"
                  << "\n2. Добавить Person"
                  << "\n3. Удалить Person по ID"
                  << "\n4. Точный поиск"
                  << "\n5. Поиск по диапазону года рождения"
                  << "\n6. Сравнить алгоритмы (бенчмарк)"
                  << "\n7. Загрузить Person из CSV"
                  << "\n8. Сохранить Person в CSV"
                  << "\n9. Сохранить результаты бенчмарка в CSV"
                  << "\n0. Выход\n";
        const int command = ReadInt("Выбор: ");
        if (command == std::numeric_limits<int>::min()) break;

        if (command == 1) PrintPeople(people);
        else if (command == 2) {
            const int id = ReadInt("ID: ");
            const std::string first = ReadText("Имя: ");
            const std::string last = ReadText("Фамилия: ");
            const int year = ReadInt("Год рождения: ");
            people.Add(Person(id, first, last, year));
            search.Rebuild(people);
            std::cout << "Запись добавлена. Индексы перестроены.\n";
        } else if (command == 3) {
            const int id = ReadInt("ID для удаления: ");
            bool removed = false;
            for (std::size_t i = 0; i < people.GetSize(); ++i) {
                if (people[i].GetId() == id) { people.RemoveAt(i); removed = true; break; }
            }
            if (removed) { search.Rebuild(people); std::cout << "Удалено. Индексы перестроены.\n"; }
            else std::cout << "Запись с таким ID не найдена.\n";
        } else if (command == 4) {
            std::cout << "Поле: 1 - имя, 2 - фамилия, 3 - год, 4 - составной ключ\n";
            const int field = ReadInt("Поле: ");
            std::cout << "Алгоритм: 1 - BST, 2 - сбалансированное BST, 3 - бинарный поиск\n";
            const int algorithmChoice = ReadInt("Алгоритм: ");
            const SearchAlgorithm algorithm = algorithmChoice == 3 ? SearchAlgorithm::BinarySearch
                : (algorithmChoice == 2 ? SearchAlgorithm::BalancedTreeIndex : SearchAlgorithm::TreeIndex);
            DynamicArray<std::size_t> found;
            if (field == 1) found = search.FindFirstName(ReadText("Имя: "), algorithm);
            else if (field == 2) found = search.FindLastName(ReadText("Фамилия: "), algorithm);
            else if (field == 3) found = search.FindBirthYear(ReadInt("Год: "), algorithm);
            else if (field == 4) {
                const std::string first = ReadText("Имя: ");
                const std::string last = ReadText("Фамилия: ");
                const int year = ReadInt("Год рождения: ");
                found = search.FindComposite(CompositeKey(first, last, year), algorithm);
            } else std::cout << "Неизвестное поле.\n";
            PrintResults(search, found);
        } else if (command == 5) {
            const int low = ReadInt("Год от: ");
            const int high = ReadInt("Год до: ");
            std::cout << "Алгоритм: 1 - BST, 2 - сбалансированное BST, 3 - бинарный поиск\n";
            const int algorithmChoice = ReadInt("Алгоритм: ");
            const SearchAlgorithm algorithm = algorithmChoice == 3 ? SearchAlgorithm::BinarySearch
                : (algorithmChoice == 2 ? SearchAlgorithm::BalancedTreeIndex : SearchAlgorithm::TreeIndex);
            PrintResults(search, search.FindYearRange(low, high, algorithm));
        } else if (command == 6) {
            const int maximum = ReadInt("Максимальный размер набора (рекомендуется 3000): ");
            const std::size_t count = maximum > 0 ? static_cast<std::size_t>(maximum) : 3000;
            const DynamicArray<BenchmarkResult> results = BenchmarkRunner::RunAll(count);
            PrintBenchmark(results);
            const std::string save = ReadText("Сохранить CSV? (y/n): ");
            if (save == "y" || save == "Y") {
                const std::string path = ReadText("Путь к CSV: ");
                std::string error;
                if (CsvIO::SaveBenchmark(path, results, error)) std::cout << "CSV сохранён.\n";
                else std::cout << error << '\n';
            }
        } else if (command == 7) {
            const std::string path = ReadText("Путь к CSV: ");
            std::string error;
            if (CsvIO::LoadPeople(path, people, error)) {
                search.Rebuild(people);
                std::cout << "Загружено записей: " << people.GetSize() << '\n';
            } else std::cout << error << '\n';
        } else if (command == 8) {
            const std::string path = ReadText("Путь к CSV: ");
            std::string error;
            if (CsvIO::SavePeople(path, people, error)) std::cout << "CSV сохранён.\n";
            else std::cout << error << '\n';
        } else if (command == 9) {
            const DynamicArray<BenchmarkResult> results = BenchmarkRunner::RunAll(2000);
            const std::string path = ReadText("Путь к CSV: ");
            std::string error;
            if (CsvIO::SaveBenchmark(path, results, error)) std::cout << "CSV сохранён.\n";
            else std::cout << error << '\n';
        } else if (command == 0) running = false;
        else std::cout << "Неизвестная команда.\n";
    }
    return 0;
}
