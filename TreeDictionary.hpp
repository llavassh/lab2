#pragma once

#include "IDictionary.hpp"
#include "BinarySearchTree.hpp"
#include "DynamicArray.hpp"
#include <cstddef>
#include <stdexcept>

// Словарь на основе исходного BinarySearchTree из предыдущей лабораторной.
// Дерево управляет ключами и обеспечивает вставку, удаление, ContainsKey и Balance.
// В оригинальном API Find возвращает bool и не отдаёт ссылку на элемент, поэтому
// для доступа к значению поддерживается отсортированный массив пар key-value.
// Он также позволяет выполнять диапазонный запрос за O(log n + k).
template <class Key, class Value>
class TreeDictionary : public IDictionary<Key, Value> {
private:
    struct Entry {
        Key key;
        Value value;

        Entry() : key(), value() {}
        Entry(const Key& entryKey, const Value& entryValue) : key(entryKey), value(entryValue) {}

        bool operator<(const Entry& other) const { return key < other.key; }
        bool operator>(const Entry& other) const { return other.key < key; }
    };

    BinarySearchTree<Entry> tree_;
    DynamicArray<Entry> orderedEntries_;

    Entry MakeProbe(const Key& key) const { return Entry(key, Value()); }

    std::size_t LowerBound(const Key& key) const {
        std::size_t left = 0;
        std::size_t right = orderedEntries_.GetSize();
        while (left < right) {
            const std::size_t middle = left + (right - left) / 2;
            if (orderedEntries_[middle].key < key) left = middle + 1;
            else right = middle;
        }
        return left;
    }

    std::size_t FindEntryIndex(const Key& key) const {
        const std::size_t position = LowerBound(key);
        if (position == orderedEntries_.GetSize()) return position;
        if (key < orderedEntries_[position].key || orderedEntries_[position].key < key)
            return orderedEntries_.GetSize();
        return position;
    }

    void InsertOrdered(const Entry& entry) {
        const std::size_t oldSize = orderedEntries_.GetSize();
        const std::size_t position = LowerBound(entry.key);
        orderedEntries_.Resize(oldSize + 1);
        for (std::size_t i = oldSize; i > position; --i)
            orderedEntries_[i] = orderedEntries_[i - 1];
        orderedEntries_[position] = entry;
    }

public:
    std::size_t GetCount() const override { return tree_.GetSize(); }

    // Дерево не резервирует узлы заранее: выделяется ровно один узел на ключ.
    std::size_t GetCapacity() const override { return tree_.GetSize(); }

    bool ContainsKey(const Key& key) const override { return tree_.Find(MakeProbe(key)); }

    Value& Get(const Key& key) override {
        const std::size_t position = FindEntryIndex(key);
        if (position == orderedEntries_.GetSize())
            throw std::out_of_range("TreeDictionary: key not found");
        return orderedEntries_[position].value;
    }

    const Value& Get(const Key& key) const override {
        const std::size_t position = FindEntryIndex(key);
        if (position == orderedEntries_.GetSize())
            throw std::out_of_range("TreeDictionary: key not found");
        return orderedEntries_[position].value;
    }

    void Add(const Key& key, const Value& element) override {
        if (ContainsKey(key))
            throw std::invalid_argument("TreeDictionary: duplicate key");

        const Entry entry(key, element);
        if (!tree_.Insert(entry))
            throw std::invalid_argument("TreeDictionary: duplicate key");
        InsertOrdered(entry);
    }

    void Remove(const Key& key) override {
        const std::size_t position = FindEntryIndex(key);
        if (position == orderedEntries_.GetSize() || !tree_.Remove(MakeProbe(key)))
            throw std::out_of_range("TreeDictionary: key not found");
        orderedEntries_.RemoveAt(position);
    }

    bool RemoveIfExists(const Key& key) {
        const std::size_t position = FindEntryIndex(key);
        if (position == orderedEntries_.GetSize()) return false;
        if (!tree_.Remove(MakeProbe(key))) return false;
        orderedEntries_.RemoveAt(position);
        return true;
    }

    void Clear() {
        tree_ = BinarySearchTree<Entry>();
        orderedEntries_.Resize(0);
    }

    bool IsTreeBalanced() { return tree_.IsBalanced(); }

    void Balance() {
        tree_ = tree_.Balance();
    }

    template <class Action>
    void ForEach(Action action) const {
        for (std::size_t i = 0; i < orderedEntries_.GetSize(); ++i)
            action(orderedEntries_[i].key, orderedEntries_[i].value);
    }

    template <class Action>
    void Range(const Key& low, const Key& high, Action action) const {
        if (high < low) return;
        std::size_t position = LowerBound(low);
        while (position < orderedEntries_.GetSize() && !(high < orderedEntries_[position].key)) {
            action(orderedEntries_[position].key, orderedEntries_[position].value);
            ++position;
        }
    }
};
