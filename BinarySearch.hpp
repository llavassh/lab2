#pragma once

#include "DynamicArray.hpp"
#include <cstddef>

// Пара: ключ атрибута и позиция объекта в исходной коллекции.
template <class Key>
struct KeyPosition {
    Key key;
    std::size_t position;
    KeyPosition() : key(), position(0) {}
    KeyPosition(const Key& itemKey, std::size_t sourcePosition)
        : key(itemKey), position(sourcePosition) {}
};

template <class Key>
bool IsKeyPositionLess(const KeyPosition<Key>& left, const KeyPosition<Key>& right) {
    if (left.key < right.key) return true;
    if (right.key < left.key) return false;
    return left.position < right.position;
}

// Ручная сортировка слиянием: O(n log n).
template <class Key>
void MergeSortRange(DynamicArray<KeyPosition<Key> >& items,
                    DynamicArray<KeyPosition<Key> >& buffer,
                    std::size_t begin, std::size_t end) {
    if (end - begin < 2) return;
    const std::size_t middle = begin + (end - begin) / 2;
    MergeSortRange(items, buffer, begin, middle);
    MergeSortRange(items, buffer, middle, end);

    std::size_t left = begin;
    std::size_t right = middle;
    std::size_t output = begin;
    while (left < middle && right < end) {
        if (IsKeyPositionLess(items[left], items[right])) buffer[output++] = items[left++];
        else buffer[output++] = items[right++];
    }
    while (left < middle) buffer[output++] = items[left++];
    while (right < end) buffer[output++] = items[right++];
    for (std::size_t i = begin; i < end; ++i) items[i] = buffer[i];
}

template <class Key>
void MergeSortKeyPositions(DynamicArray<KeyPosition<Key> >& items) {
    DynamicArray<KeyPosition<Key> > buffer(items.GetSize());
    MergeSortRange(items, buffer, 0, items.GetSize());
}

template <class Key>
std::size_t LowerBoundKey(const DynamicArray<KeyPosition<Key> >& items, const Key& key) {
    std::size_t left = 0;
    std::size_t right = items.GetSize();
    while (left < right) {
        const std::size_t middle = left + (right - left) / 2;
        if (items[middle].key < key) left = middle + 1;
        else right = middle;
    }
    return left;
}

template <class Key>
std::size_t UpperBoundKey(const DynamicArray<KeyPosition<Key> >& items, const Key& key) {
    std::size_t left = 0;
    std::size_t right = items.GetSize();
    while (left < right) {
        const std::size_t middle = left + (right - left) / 2;
        if (!(key < items[middle].key)) left = middle + 1;
        else right = middle;
    }
    return left;
}

template <class Key>
DynamicArray<std::size_t> BinarySearchPositions(
        const DynamicArray<KeyPosition<Key> >& items, const Key& key) {
    const std::size_t first = LowerBoundKey(items, key);
    const std::size_t last = UpperBoundKey(items, key);
    DynamicArray<std::size_t> result(last - first);
    for (std::size_t i = first; i < last; ++i) result[i - first] = items[i].position;
    return result;
}

template <class Key>
DynamicArray<std::size_t> BinarySearchRangePositions(
        const DynamicArray<KeyPosition<Key> >& items, const Key& low, const Key& high) {
    if (high < low) return DynamicArray<std::size_t>();
    const std::size_t first = LowerBoundKey(items, low);
    const std::size_t last = UpperBoundKey(items, high);
    DynamicArray<std::size_t> result(last - first);
    for (std::size_t i = first; i < last; ++i) result[i - first] = items[i].position;
    return result;
}

template <class Key>
bool BinarySearchContains(const DynamicArray<KeyPosition<Key> >& items, const Key& key) {
    const std::size_t position = LowerBoundKey(items, key);
    return position < items.GetSize() && !(key < items[position].key) && !(items[position].key < key);
}
