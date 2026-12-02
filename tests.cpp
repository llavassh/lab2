#include "DynamicArray.hpp"
#include "Person.hpp"
#include "CompositeKey.hpp"
#include "TreeDictionary.hpp"
#include "PersonSearchService.hpp"
#include "Benchmark.hpp"
#include "CsvIO.hpp"
#include <iostream>
#include <stdexcept>
#include <cstdio>
#include <fstream>

#define CHECK(condition) do { \
    if (!(condition)) { \
        std::cerr << "CHECK failed: " << #condition << " at " << __FILE__ << ':' << __LINE__ << '\n'; \
        return false; \
    } \
} while (false)

static void AppendInt(const int& value, DynamicArray<int>& output) {
    output.Add(value);
}

static bool TestDynamicArray() {
    DynamicArray<int> values;
    CHECK(values.GetSize() == 0);
    for (int i = 0; i < 100; ++i) values.Add(i);
    CHECK(values.GetSize() == 100);
    CHECK(values.GetCapacity() >= 100);
    CHECK(values[50] == 50);

    DynamicArray<int> copy(values);
    CHECK(copy.GetSize() == values.GetSize());
    copy[50] = -1;
    CHECK(values[50] == 50);

    DynamicArray<int> assigned;
    assigned = values;
    CHECK(assigned.GetSize() == 100 && assigned[99] == 99);
    assigned.RemoveAt(0);
    CHECK(assigned.GetSize() == 99 && assigned[0] == 1);
    assigned.Resize(0);
    CHECK(assigned.GetSize() == 0);

    bool threw = false;
    try { (void)values[100]; } catch (const IndexOutOfRange&) { threw = true; }
    CHECK(threw);
    return true;
}

static bool TestBinarySearchTree() {
    BinarySearchTree<int> tree;
    const int values[] = {8, 3, 10, 1, 6, 14, 4, 7, 13};
    for (std::size_t i = 0; i < sizeof(values) / sizeof(values[0]); ++i)
        CHECK(tree.Insert(values[i]));
    CHECK(!tree.Insert(6));
    CHECK(tree.GetSize() == 9);
    CHECK(tree.Find(10));
    CHECK(!tree.Find(99));

    DynamicArray<int> ordered;
    tree.Thread("LKR");
    tree.TraverseThreaded(AppendInt, ordered);
    CHECK(ordered.GetSize() == 9);
    for (std::size_t i = 1; i < ordered.GetSize(); ++i)
        CHECK(ordered[i - 1] < ordered[i]);

    BinarySearchTree<int> balanced = tree.Balance();
    CHECK(balanced.GetSize() == tree.GetSize());
    CHECK(balanced.IsBalanced());
    CHECK(tree.Find(8)); // Balance returns a new tree and leaves the original unchanged.

    BinarySearchTree<int> degenerate;
    for (int value = 1; value <= 15; ++value) degenerate.Insert(value);
    CHECK(!degenerate.IsBalanced());
    BinarySearchTree<int> rebuilt = degenerate.Balance();
    CHECK(rebuilt.IsBalanced());
    CHECK(degenerate.GetSize() == 15);

    DynamicArray<int> threaded;
    tree.Thread("KLR");
    tree.TraverseThreaded(AppendInt, threaded);
    CHECK(threaded.GetSize() == 9 && threaded[0] == 8);

    threaded.Resize(0);
    tree.Thread("LRK");
    tree.TraverseThreaded(AppendInt, threaded);
    CHECK(threaded.GetSize() == 9 && threaded[8] == 8);

    CHECK(tree.Remove(1));  // leaf
    CHECK(tree.Remove(14)); // one child
    CHECK(tree.Remove(3));  // two children
    CHECK(tree.Remove(8));  // root with two children
    CHECK(!tree.Remove(500));
    CHECK(tree.GetSize() == 5);
    CHECK(!tree.Find(8));
    return true;
}

static bool TestDictionary() {
    TreeDictionary<int, std::string> dictionary;
    CHECK(dictionary.GetCount() == 0 && dictionary.GetCapacity() == 0);
    dictionary.Add(5, "five");
    dictionary.Add(2, "two");
    dictionary.Add(8, "eight");
    CHECK(dictionary.GetCount() == 3 && dictionary.GetCapacity() == 3);
    CHECK(dictionary.ContainsKey(2));
    CHECK(dictionary.Get(5) == "five");

    bool duplicateThrew = false;
    try { dictionary.Add(5, "another"); }
    catch (const std::invalid_argument&) { duplicateThrew = true; }
    CHECK(duplicateThrew);

    bool getThrew = false;
    try { (void)dictionary.Get(50); }
    catch (const std::out_of_range&) { getThrew = true; }
    CHECK(getThrew);

    std::size_t rangeCount = 0;
    dictionary.Range(5, 9, [&rangeCount](int, const std::string&) { ++rangeCount; });
    CHECK(rangeCount == 2);
    dictionary.Remove(8);
    CHECK(!dictionary.ContainsKey(8));
    CHECK(dictionary.GetCount() == 2);
    CHECK(dictionary.RemoveIfExists(2));
    CHECK(!dictionary.ContainsKey(2));

    bool removeThrew = false;
    try { dictionary.Remove(100); }
    catch (const std::out_of_range&) { removeThrew = true; }
    CHECK(removeThrew);

    dictionary.Add(1, "one");
    dictionary.Balance();
    CHECK(dictionary.IsTreeBalanced());
    dictionary.Clear();
    CHECK(dictionary.GetCount() == 0);
    return true;
}

static bool TestIndexingAndSearch() {
    DynamicArray<Person> people;
    people.Add(Person(1, "Ivan", "Ivanov", 2005));
    people.Add(Person(2, "Petr", "Petrov", 2006));
    people.Add(Person(3, "Dmitry", "Ivanov", 2007));
    people.Add(Person(4, "Ivan", "Sidorov", 2005));
    people.Add(Person(5, "Maria", "Ivanova", 2006));
    people.Add(Person(6, "Ivan", "Ivanov", 2005));

    const int originalFirstId = people[0].GetId();
    PersonSearchService search(people);
    CHECK(search.FindLastName("Ivanov", SearchAlgorithm::TreeIndex).GetSize() == 3);
    CHECK(search.FindFirstName("Ivan", SearchAlgorithm::TreeIndex).GetSize() == 3);
    CHECK(search.FindFirstName("Ivan", SearchAlgorithm::BalancedTreeIndex).GetSize() == 3);
    CHECK(search.FindBirthYear(2006, SearchAlgorithm::TreeIndex).GetSize() == 2);
    CHECK(search.FindComposite(CompositeKey("Ivan", "Ivanov", 2005),
                               SearchAlgorithm::TreeIndex).GetSize() == 2);
    CHECK(search.FindComposite(CompositeKey("Ivan", "Ivanov", 2005),
                               SearchAlgorithm::BinarySearch).GetSize() == 2);
    CHECK(search.FindYearRange(2005, 2006, SearchAlgorithm::TreeIndex).GetSize() == 5);
    CHECK(search.FindYearRange(2005, 2006, SearchAlgorithm::BalancedTreeIndex).GetSize() == 5);
    CHECK(search.FindYearRange(2006, 2005, SearchAlgorithm::TreeIndex).GetSize() == 0);
    CHECK(people[0].GetId() == originalFirstId); // Indexing never sorts the source collection.

    const DynamicArray<std::size_t> treeResult = search.FindLastName("Ivanov", SearchAlgorithm::TreeIndex);
    const DynamicArray<std::size_t> binaryResult = search.FindLastName("Ivanov", SearchAlgorithm::BinarySearch);
    CHECK(treeResult.GetSize() == binaryResult.GetSize());
    for (std::size_t i = 0; i < treeResult.GetSize(); ++i) CHECK(treeResult[i] == binaryResult[i]);

    const DynamicArray<std::size_t> treeRange = search.FindYearRange(2005, 2006, SearchAlgorithm::TreeIndex);
    const DynamicArray<std::size_t> binaryRange = search.FindYearRange(2005, 2006, SearchAlgorithm::BinarySearch);
    CHECK(treeRange.GetSize() == binaryRange.GetSize());
    for (std::size_t i = 0; i < treeRange.GetSize(); ++i) CHECK(treeRange[i] == binaryRange[i]);
    CHECK(search.FindFirstName("Unknown", SearchAlgorithm::BinarySearch).GetSize() == 0);

    DynamicArray<Person> replacement;
    replacement.Add(Person(99, "Oleg", "Smirnov", 2004));
    search.Rebuild(replacement);
    CHECK(search.FindFirstName("Oleg", SearchAlgorithm::TreeIndex).GetSize() == 1);
    CHECK(search.FindFirstName("Ivan", SearchAlgorithm::BinarySearch).GetSize() == 0);
    return true;
}

static bool TestCsvAndBenchmark() {
    DynamicArray<Person> people;
    people.Add(Person(1, "Иван, Иван\nвторое имя", "Петров\"ич", 2005));
    people.Add(Person(2, "Maria", "Ivanova", 2006));
    std::string error;
    const std::string path = "lab2_test_people.csv";
    CHECK(CsvIO::SavePeople(path, people, error));
    DynamicArray<Person> loaded;
    CHECK(CsvIO::LoadPeople(path, loaded, error));
    CHECK(loaded.GetSize() == 2);
    CHECK(loaded[0].GetFirstName() == people[0].GetFirstName());
    CHECK(loaded[0].GetLastName() == people[0].GetLastName());
    std::remove(path.c_str());

    const std::string badPath = "lab2_test_bad.csv";
    {
        std::ofstream bad(badPath.c_str());
        bad << "id,firstName,lastName,birthYear\n1,broken,record\n";
    }
    const std::size_t oldSize = loaded.GetSize();
    CHECK(!CsvIO::LoadPeople(badPath, loaded, error));
    CHECK(loaded.GetSize() == oldSize);
    std::remove(badPath.c_str());

    const BenchmarkResult result = BenchmarkRunner::Run(100, DatasetOrder::Random);
    CHECK(result.elementCount == 100);
    CHECK(result.treeBuildMilliseconds >= 0.0);
    const DynamicArray<BenchmarkResult> all = BenchmarkRunner::RunAll(120);
    CHECK(all.GetSize() == 9);
    return true;
}

int main() {
    if (!TestDynamicArray()) return 1;
    if (!TestBinarySearchTree()) return 1;
    if (!TestDictionary()) return 1;
    if (!TestIndexingAndSearch()) return 1;
    if (!TestCsvAndBenchmark()) return 1;
    std::cout << "All Lab 2 tests passed\n";
    return 0;
}
