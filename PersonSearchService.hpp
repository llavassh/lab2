#pragma once

#include "PersonIndex.hpp"
#include "BinarySearch.hpp"
#include <memory>
#include <cstddef>
#include <string>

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
        const std::size_t count = people.GetSize();
        firstNameSorted_.Resize(count);
        lastNameSorted_.Resize(count);
        birthYearSorted_.Resize(count);
        compositeSorted_.Resize(count);

        for (std::size_t i = 0; i < count; ++i) {
            const Person& person = people[i];
            const std::string firstName = person.GetFirstName();
            const std::string lastName = person.GetLastName();
            const int birthYear = person.GetBirthYear();
            firstNameSorted_[i] = KeyPosition<std::string>(firstName, i);
            lastNameSorted_[i] = KeyPosition<std::string>(lastName, i);
            birthYearSorted_[i] = KeyPosition<int>(birthYear, i);
            compositeSorted_[i] = KeyPosition<CompositeKey>(
                CompositeKey(firstName, lastName, birthYear), i);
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
