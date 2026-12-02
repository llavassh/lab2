#pragma once

#include "Person.hpp"
#include "CompositeKey.hpp"
#include "TreeDictionary.hpp"
#include <cstddef>
#include <stdexcept>

// Набор индексов. Значение каждого ключа - позиции записей в исходной коллекции.
// Сама коллекция Person не сортируется и не переставляется.
class PersonIndex {
public:
    typedef DynamicArray<std::size_t> Bucket;

private:
    TreeDictionary<std::string, Bucket> byFirstName_;
    TreeDictionary<std::string, Bucket> byLastName_;
    TreeDictionary<int, Bucket> byBirthYear_;
    TreeDictionary<CompositeKey, Bucket> byComposite_;
    const DynamicArray<Person>* source_;

    template <class Key>
    static void AddPosition(TreeDictionary<Key, Bucket>& index,
                            const Key& key, std::size_t position) {
        if (index.ContainsKey(key)) {
            index.Get(key).Add(position);
        } else {
            Bucket positions;
            positions.Add(position);
            index.Add(key, positions);
        }
    }

    template <class Key>
    static Bucket CopyOrEmpty(const TreeDictionary<Key, Bucket>& index, const Key& key) {
        if (index.ContainsKey(key)) return index.Get(key);
        return Bucket();
    }

public:
    explicit PersonIndex(const DynamicArray<Person>& people) : source_(nullptr) { Build(people); }
    PersonIndex(const PersonIndex&) = delete;
    PersonIndex& operator=(const PersonIndex&) = delete;

    void Build(const DynamicArray<Person>& people) {
        source_ = &people;
        byFirstName_.Clear();
        byLastName_.Clear();
        byBirthYear_.Clear();
        byComposite_.Clear();

        for (std::size_t i = 0; i < people.GetSize(); ++i) {
            const Person& person = people[i];
            const std::string firstName = person.GetFirstName();
            const std::string lastName = person.GetLastName();
            const int birthYear = person.GetBirthYear();

            AddPosition(byFirstName_, firstName, i);
            AddPosition(byLastName_, lastName, i);
            AddPosition(byBirthYear_, birthYear, i);
            AddPosition(byComposite_, CompositeKey(firstName, lastName, birthYear), i);
        }
    }

    const DynamicArray<Person>& GetSource() const {
        if (!source_) throw std::logic_error("PersonIndex has no source collection");
        return *source_;
    }

    Bucket FindFirstName(const std::string& key) const { return CopyOrEmpty(byFirstName_, key); }
    Bucket FindLastName(const std::string& key) const { return CopyOrEmpty(byLastName_, key); }
    Bucket FindBirthYear(int year) const { return CopyOrEmpty(byBirthYear_, year); }
    Bucket FindComposite(const CompositeKey& key) const { return CopyOrEmpty(byComposite_, key); }

    Bucket FindYearRange(int low, int high) const {
        Bucket result;
        if (low > high) return result;
        byBirthYear_.Range(low, high, [&result](int, const Bucket& positions) {
            for (std::size_t i = 0; i < positions.GetSize(); ++i)
                result.Add(positions[i]);
        });
        return result;
    }

    void BalanceAll() {
        byFirstName_.Balance();
        byLastName_.Balance();
        byBirthYear_.Balance();
        byComposite_.Balance();
    }

    std::size_t GetFirstNameKeyCount() const { return byFirstName_.GetCount(); }
    std::size_t GetLastNameKeyCount() const { return byLastName_.GetCount(); }
    std::size_t GetBirthYearKeyCount() const { return byBirthYear_.GetCount(); }
    std::size_t GetCompositeKeyCount() const { return byComposite_.GetCount(); }
};
