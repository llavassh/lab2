#include "DynamicArray.hpp"
#include "Person.hpp"
#include "CompositeKey.hpp"
#include "BinarySearchTree.hpp"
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

static bool TestDynamicArray() {
    DynamicArray<int> values;
    CHECK(values.IsEmpty());
    for (int i = 0; i < 100; ++i) values.Add(i);
    CHECK(values.GetSize() == 100);
    CHECK(values.GetCapacity() >= 100);
    CHECK(values[50] == 50);
    DynamicArray<int> copy(values);
    CHECK(copy.GetSize() == values.GetSize());
    copy[50] = -1;
    CHECK(values[50] == 50);
    DynamicArray<int> moved(std::move(copy));
    CHECK(moved.GetSize() == 100);
    CHECK(copy.GetSize() == 0);
    moved.RemoveAt(0);
    CHECK(moved[0] == 1);
    DynamicArray<int> selfAppend;
    selfAppend.Add(42);
    selfAppend.Add(selfAppend[0]); // Must remain safe when Add triggers reallocation.
    CHECK(selfAppend.GetSize() == 2 && selfAppend[1] == 42);
    moved.Clear();
    CHECK(moved.IsEmpty());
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
    CHECK(tree.FindItem(7) != nullptr && *tree.FindItem(7) == 7);
    CHECK(tree.FindItem(99) == nullptr);

    DynamicArray<int> ordered;
    tree.InOrder([&ordered](int value) { ordered.Add(value); });
    CHECK(ordered.GetSize() == 9);
    for (std::size_t i = 1; i < ordered.GetSize(); ++i) CHECK(ordered[i - 1] < ordered[i]);

    DynamicArray<int> range;
    tree.Range(4, 10, [&range](int value) { range.Add(value); });
    CHECK(range.GetSize() == 5);
    CHECK(range[0] == 4 && range[4] == 10);

    BinarySearchTree<int> balanced = tree.Balance();
    CHECK(balanced.GetSize() == tree.GetSize());
    CHECK(balanced.IsBalanced());
    CHECK(tree.Find(8)); // Balance returns a new tree and leaves the source unchanged.
    BinarySearchTree<int> degenerate;
    for (int value = 1; value <= 15; ++value) degenerate.Insert(value);
    CHECK(degenerate.GetHeight() == 15);
    BinarySearchTree<int> rebuilt = degenerate.Balance();
    CHECK(rebuilt.IsBalanced());
    CHECK(rebuilt.GetHeight() <= 4);
    CHECK(degenerate.GetHeight() == 15);

    DynamicArray<int> threaded;
    tree.Thread();
    tree.TraverseThreaded([&threaded](int value) { threaded.Add(value); });
    CHECK(threaded.GetSize() == ordered.GetSize());
    for (std::size_t i = 0; i < ordered.GetSize(); ++i) CHECK(threaded[i] == ordered[i]);

    threaded.Clear();
    tree.Thread(BinarySearchTree<int>::TraversalOrder::PreOrder);
    tree.TraverseThreaded([&threaded](int value) { threaded.Add(value); });
    CHECK(threaded.GetSize() == 9 && threaded[0] == 8);

    threaded.Clear();
    tree.Thread(BinarySearchTree<int>::TraversalOrder::PostOrder);
    tree.TraverseThreaded([&threaded](int value) { threaded.Add(value); });
    CHECK(threaded.GetSize() == 9 && threaded[8] == 8);
    CHECK(tree.Insert(2)); // Any structural change invalidates the old thread chain.
    threaded.Clear();
    tree.TraverseThreaded([&threaded](int value) { threaded.Add(value); });
    CHECK(threaded.IsEmpty());
    CHECK(tree.Remove(2));

    CHECK(tree.Remove(1)); // leaf
    CHECK(tree.Remove(14)); // one child
    CHECK(tree.Remove(3)); // two children
    CHECK(tree.Remove(8)); // root with two children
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
    dictionary.Remove(8);
    CHECK(!dictionary.ContainsKey(8));
    CHECK(dictionary.GetCount() == 2);
    CHECK(dictionary.RemoveIfExists(2));
    CHECK(!dictionary.ContainsKey(2));
    bool removeThrew = false;
    try { dictionary.Remove(100); }
    catch (const std::out_of_range&) { removeThrew = true; }
    CHECK(removeThrew);
    std::size_t rangeCount = 0;
    dictionary.Range(5, 9, [&rangeCount](int, const std::string&) { ++rangeCount; });
    CHECK(rangeCount == 1);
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

    const int originalFirstId = people[0].id;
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
    CHECK(people[0].id == originalFirstId); // Indexing never sorts the source collection.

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
    CHECK(loaded[0].firstName == people[0].firstName);
    CHECK(loaded[0].lastName == people[0].lastName);
    std::remove(path.c_str());

    // Failed import must not partially replace the caller's current collection.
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
    CHECK(result.treeHeight > 0);
    CHECK(result.treeBuildMilliseconds >= 0.0);
    CHECK(result.balancedTreeHeight > 0);
    CHECK(result.balancedTreeHeight <= result.treeHeight);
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
