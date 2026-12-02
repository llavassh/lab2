#pragma once
#include "PersonIndex.hpp"
#include "BinarySearch.hpp"
#include <memory>
#include <cstddef>

enum class SearchAlgorithm { TreeIndex, BalancedTreeIndex, BinarySearch };

class PersonSearchService {
private:
    const DynamicArray<Person>* people_;
    std::unique_ptr<PersonIndex> treeIndex_;
    std::unique_ptr<PersonIndex> balancedTreeIndex_;
    DynamicArray<KeyPosition<std::string> > firstNameSorted_;
    DynamicArray<KeyPosition<std::string> > lastNameSorted_;
    DynamicArray<KeyPosition<int> > birthYearSorted_;
    DynamicArray<KeyPosition<CompositeKey> > compositeSorted_;

    const PersonIndex& SelectTreeIndex(SearchAlgorithm algorithm) const {
        return algorithm == SearchAlgorithm::BalancedTreeIndex ? *balancedTreeIndex_ : *treeIndex_;
    }

    void BuildSortedIndexes(const DynamicArray<Person>& people) {
        firstNameSorted_.Clear();
        lastNameSorted_.Clear();
        birthYearSorted_.Clear();
        compositeSorted_.Clear();
        firstNameSorted_.Reserve(people.GetSize());
        lastNameSorted_.Reserve(people.GetSize());
        birthYearSorted_.Reserve(people.GetSize());
        compositeSorted_.Reserve(people.GetSize());
        for (std::size_t i = 0; i < people.GetSize(); ++i) {
            const Person& person = people[i];
            firstNameSorted_.Add(KeyPosition<std::string>(person.firstName, i));
            lastNameSorted_.Add(KeyPosition<std::string>(person.lastName, i));
            birthYearSorted_.Add(KeyPosition<int>(person.birthYear, i));
            compositeSorted_.Add(KeyPosition<CompositeKey>(
                CompositeKey(person.firstName, person.lastName, person.birthYear), i));
        }
        MergeSortKeyPositions(firstNameSorted_);
        MergeSortKeyPositions(lastNameSorted_);
        MergeSortKeyPositions(birthYearSorted_);
        MergeSortKeyPositions(compositeSorted_);
    }

public:
    explicit PersonSearchService(const DynamicArray<Person>& people)
        : people_(nullptr), treeIndex_(nullptr), balancedTreeIndex_(nullptr) { Rebuild(people); }

    void Rebuild(const DynamicArray<Person>& people) {
        people_ = &people;
        treeIndex_.reset(new PersonIndex(people));
        balancedTreeIndex_.reset(new PersonIndex(people));
        balancedTreeIndex_->BalanceAll();
        BuildSortedIndexes(people);
    }

    const DynamicArray<Person>& GetPeople() const { return *people_; }
    const Person& GetPerson(std::size_t position) const { return people_->Get(position); }

    DynamicArray<std::size_t> FindFirstName(const std::string& key, SearchAlgorithm algorithm) const {
        return algorithm == SearchAlgorithm::BinarySearch
            ? BinarySearchPositions(firstNameSorted_, key) : SelectTreeIndex(algorithm).FindFirstName(key);
    }

    DynamicArray<std::size_t> FindLastName(const std::string& key, SearchAlgorithm algorithm) const {
        return algorithm == SearchAlgorithm::BinarySearch
            ? BinarySearchPositions(lastNameSorted_, key) : SelectTreeIndex(algorithm).FindLastName(key);
    }

    DynamicArray<std::size_t> FindBirthYear(int year, SearchAlgorithm algorithm) const {
        return algorithm == SearchAlgorithm::BinarySearch
            ? BinarySearchPositions(birthYearSorted_, year) : SelectTreeIndex(algorithm).FindBirthYear(year);
    }

    DynamicArray<std::size_t> FindComposite(const CompositeKey& key, SearchAlgorithm algorithm) const {
        return algorithm == SearchAlgorithm::BinarySearch
            ? BinarySearchPositions(compositeSorted_, key) : SelectTreeIndex(algorithm).FindComposite(key);
    }

    DynamicArray<std::size_t> FindYearRange(int low, int high, SearchAlgorithm algorithm) const {
        return algorithm == SearchAlgorithm::BinarySearch
            ? BinarySearchRangePositions(birthYearSorted_, low, high)
            : SelectTreeIndex(algorithm).FindYearRange(low, high);
    }
};
