#pragma once
#include "IDictionary.hpp"
#include "BinarySearchTree.hpp"
#include <cstddef>
#include <stdexcept>

template <class Key, class Value>
class TreeDictionary : public IDictionary<Key, Value> {
private:
    struct Entry {
        Key key;
        Value value;
        Entry() : key(), value() {}
        Entry(const Key& entryKey, const Value& entryValue) : key(entryKey), value(entryValue) {}
        bool operator<(const Entry& other) const { return key < other.key; }
    };

    BinarySearchTree<Entry> tree_;

    Entry MakeProbe(const Key& key) const { return Entry(key, Value()); }

public:
    std::size_t GetCount() const override { return tree_.GetSize(); }

    // Узлы дерева выделяются по одному. Свободных зарезервированных узлов нет,
    // поэтому текущая вместимость равна числу уже выделенных узлов.
    std::size_t GetCapacity() const override { return tree_.GetSize(); }

    bool ContainsKey(const Key& key) const override { return tree_.Find(MakeProbe(key)); }

    Value& Get(const Key& key) override {
        Entry* entry = tree_.FindItem(MakeProbe(key));
        if (!entry) throw std::out_of_range("TreeDictionary: key not found");
        return entry->value;
    }

    const Value& Get(const Key& key) const override {
        const Entry* entry = tree_.FindItem(MakeProbe(key));
        if (!entry) throw std::out_of_range("TreeDictionary: key not found");
        return entry->value;
    }

    void Add(const Key& key, const Value& element) override {
        if (!tree_.Insert(Entry(key, element)))
            throw std::invalid_argument("TreeDictionary: duplicate key");
    }

    void Remove(const Key& key) override {
        if (!tree_.Remove(MakeProbe(key)))
            throw std::out_of_range("TreeDictionary: key not found");
    }

    bool RemoveIfExists(const Key& key) { return tree_.Remove(MakeProbe(key)); }
    void Clear() { tree_.Clear(); }
    std::size_t GetTreeHeight() const { return tree_.GetHeight(); }
    bool IsTreeBalanced() const { return tree_.IsBalanced(); }
    void Balance() { tree_ = tree_.Balance(); }
    void ThreadInOrder() { tree_.Thread(BinarySearchTree<Entry>::TraversalOrder::InOrder); }

    template <class Action>
    void ForEach(Action action) const {
        tree_.InOrder([&action](const Entry& entry) { action(entry.key, entry.value); });
    }

    template <class Action>
    void Range(const Key& low, const Key& high, Action action) const {
        tree_.Range(MakeProbe(low), MakeProbe(high),
            [&action](const Entry& entry) { action(entry.key, entry.value); });
    }
};
