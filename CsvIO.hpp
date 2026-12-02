#pragma once
#include "Person.hpp"
#include "DynamicArray.hpp"
#include "Benchmark.hpp"
#include <fstream>
#include <string>
#include <cstdlib>
#include <cerrno>

namespace CsvIO {
    inline void WriteField(std::ostream& output, const std::string& value) {
        bool quote = false;
        for (std::size_t i = 0; i < value.size(); ++i)
            if (value[i] == ',' || value[i] == '"' || value[i] == '\n' || value[i] == '\r') quote = true;
        if (!quote) { output << value; return; }
        output << '"';
        for (std::size_t i = 0; i < value.size(); ++i) {
            if (value[i] == '"') output << "\"\"";
            else output << value[i];
        }
        output << '"';
    }

    inline bool ReadRecord(std::istream& input, std::string& record) {
        record.clear();
        bool inQuotes = false;
        bool hasCharacters = false;
        char ch = 0;
        while (input.get(ch)) {
            hasCharacters = true;
            if (ch == '"') {
                record += ch;
                if (inQuotes && input.peek() == '"') {
                    input.get(ch);
                    record += ch;
                } else {
                    inQuotes = !inQuotes;
                }
            } else if (ch == '\n' && !inQuotes) {
                return true;
            } else if (ch == '\r' && !inQuotes) {
                // Игнорируем CR в окончаниях строк CRLF.
            } else {
                record += ch;
            }
        }
        return hasCharacters;
    }

    inline bool ParseLine(const std::string& line, DynamicArray<std::string>& fields) {
        fields.Clear();
        std::string field;
        bool inQuotes = false;
        for (std::size_t i = 0; i < line.size(); ++i) {
            const char ch = line[i];
            if (inQuotes) {
                if (ch == '"') {
                    if (i + 1 < line.size() && line[i + 1] == '"') { field += '"'; ++i; }
                    else inQuotes = false;
                } else field += ch;
            } else {
                if (ch == ',') { fields.Add(field); field.clear(); }
                else if (ch == '"' && field.empty()) inQuotes = true;
                else field += ch;
            }
        }
        if (inQuotes) return false;
        fields.Add(field);
        return true;
    }

    inline bool ParseInt(const std::string& text, int& value) {
        if (text.empty()) return false;
        char* end = nullptr;
        errno = 0;
        const long parsed = std::strtol(text.c_str(), &end, 10);
        if (errno != 0 || end == text.c_str() || *end != '\0' ||
            parsed < -2147483647L - 1L || parsed > 2147483647L) return false;
        value = static_cast<int>(parsed);
        return true;
    }

    inline bool SavePeople(const std::string& path, const DynamicArray<Person>& people,
                           std::string& error) {
        std::ofstream output(path.c_str(), std::ios::out | std::ios::trunc);
        if (!output) { error = "Не удалось открыть файл для записи"; return false; }
        output << "id,firstName,lastName,birthYear\n";
        for (std::size_t i = 0; i < people.GetSize(); ++i) {
            const Person& person = people[i];
            output << person.id << ',';
            WriteField(output, person.firstName); output << ',';
            WriteField(output, person.lastName); output << ',';
            output << person.birthYear << '\n';
        }
        if (!output.good()) { error = "Ошибка при записи CSV"; return false; }
        return true;
    }

    inline bool LoadPeople(const std::string& path, DynamicArray<Person>& people,
                           std::string& error) {
        std::ifstream input(path.c_str());
        if (!input) { error = "Не удалось открыть CSV-файл"; return false; }
        std::string line;
        if (!ReadRecord(input, line)) { error = "CSV-файл пуст"; return false; }
        DynamicArray<Person> loaded;
        DynamicArray<std::string> fields;
        std::size_t lineNumber = 1;
        while (ReadRecord(input, line)) {
            ++lineNumber;
            if (line.empty()) continue;
            if (!ParseLine(line, fields) || fields.GetSize() != 4) {
                error = "Некорректная CSV-строка: " + std::to_string(lineNumber);
                return false;
            }
            int id = 0;
            int year = 0;
            if (!ParseInt(fields[0], id) || !ParseInt(fields[3], year)) {
                error = "Некорректный числовой столбец в строке: " + std::to_string(lineNumber);
                return false;
            }
            loaded.Add(Person(id, fields[1], fields[2], year));
        }
        if (input.bad()) { error = "Ошибка чтения CSV"; return false; }
        people = std::move(loaded);
        return true;
    }

    inline bool SaveBenchmark(const std::string& path,
                              const DynamicArray<BenchmarkResult>& results,
                              std::string& error) {
        std::ofstream output(path.c_str(), std::ios::out | std::ios::trunc);
        if (!output) { error = "Не удалось открыть файл для записи"; return false; }
        output << "input_order,count,tree_build_ms,tree_balance_ms,sorted_sequence_build_ms,tree_search_ms,balanced_tree_search_ms,binary_search_ms,tree_height,balanced_tree_height\n";
        for (std::size_t i = 0; i < results.GetSize(); ++i) {
            const BenchmarkResult& row = results[i];
            output << row.inputOrder << ',' << row.elementCount << ','
                   << row.treeBuildMilliseconds << ',' << row.treeBalanceMilliseconds << ','
                   << row.sortedSequenceBuildMilliseconds << ',' << row.treeSearchMilliseconds << ','
                   << row.balancedTreeSearchMilliseconds << ',' << row.binarySearchMilliseconds << ','
                   << row.treeHeight << ',' << row.balancedTreeHeight << '\n';
        }
        if (!output.good()) { error = "Ошибка при записи результатов бенчмарка"; return false; }
        return true;
    }
}
