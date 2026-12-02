#pragma once
#include "BinarySearchTree.hpp"
#include "DynamicArray.hpp"
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <string>

struct BenchmarkResult {
    std::string inputOrder;
    std::size_t elementCount;
    double treeBuildMilliseconds;
    double treeBalanceMilliseconds;
    double sortedSequenceBuildMilliseconds;
    double treeSearchMilliseconds;
    double balancedTreeSearchMilliseconds;
    double binarySearchMilliseconds;
    std::size_t treeHeight;
    std::size_t balancedTreeHeight;

    BenchmarkResult()
        : inputOrder(), elementCount(0), treeBuildMilliseconds(0), treeBalanceMilliseconds(0),
          sortedSequenceBuildMilliseconds(0), treeSearchMilliseconds(0),
          balancedTreeSearchMilliseconds(0), binarySearchMilliseconds(0),
          treeHeight(0), balancedTreeHeight(0) {}
};

enum class DatasetOrder { Ascending, Descending, Random };

class BenchmarkRunner {
private:
    static unsigned int NextRandom(unsigned int& state) {
        state = state * 1664525u + 1013904223u;
        return state;
    }

    static const char* OrderName(DatasetOrder order) {
        if (order == DatasetOrder::Ascending) return "ascending";
        if (order == DatasetOrder::Descending) return "descending";
        return "random";
    }

    static DynamicArray<int> CreateKeys(std::size_t count, DatasetOrder order, unsigned int seed) {
        DynamicArray<int> keys(count);
        for (std::size_t i = 0; i < count; ++i) {
            keys[i] = static_cast<int>(i + 1);
            if (order == DatasetOrder::Descending)
                keys[i] = static_cast<int>(count - i);
        }
        if (order == DatasetOrder::Random) {
            for (std::size_t i = count; i > 1; --i) {
                const std::size_t j = NextRandom(seed) % i;
                const int temporary = keys[i - 1];
                keys[i - 1] = keys[j];
                keys[j] = temporary;
            }
        }
        return keys;
    }

public:
    static BenchmarkResult Run(std::size_t count, DatasetOrder order) {
        BenchmarkResult result;
        result.inputOrder = OrderName(order);
        result.elementCount = count;
        if (count == 0) return result;

        const DynamicArray<int> keys = CreateKeys(count, order,
            static_cast<unsigned int>(count * 7919u + static_cast<unsigned int>(order)));

        BinarySearchTree<int> tree;
        const std::chrono::steady_clock::time_point treeStart = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < keys.GetSize(); ++i) tree.Insert(keys[i]);
        const std::chrono::steady_clock::time_point treeEnd = std::chrono::steady_clock::now();
        result.treeBuildMilliseconds = std::chrono::duration<double, std::milli>(treeEnd - treeStart).count();
        result.treeHeight = tree.GetHeight();

        BinarySearchTree<int> balancedTree;
        const std::chrono::steady_clock::time_point balanceStart = std::chrono::steady_clock::now();
        balancedTree = tree.Balance();
        const std::chrono::steady_clock::time_point balanceEnd = std::chrono::steady_clock::now();
        result.treeBalanceMilliseconds =
            std::chrono::duration<double, std::milli>(balanceEnd - balanceStart).count();
        result.balancedTreeHeight = balancedTree.GetHeight();

        DynamicArray<KeyPosition<int> > sorted;
        const std::chrono::steady_clock::time_point sortedStart = std::chrono::steady_clock::now();
        sorted.Reserve(count);
        for (std::size_t i = 0; i < keys.GetSize(); ++i)
            sorted.Add(KeyPosition<int>(keys[i], i));
        MergeSortKeyPositions(sorted);
        const std::chrono::steady_clock::time_point sortedEnd = std::chrono::steady_clock::now();
        result.sortedSequenceBuildMilliseconds =
            std::chrono::duration<double, std::milli>(sortedEnd - sortedStart).count();

        const std::size_t queryCount = count < 1000 ? 1000 : 5000;
        volatile std::size_t checksum = 0;
        const std::chrono::steady_clock::time_point treeSearchStart = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < queryCount; ++i) {
            const int query = static_cast<int>((i * 104729u) % (count * 2u + 1u));
            if (tree.Find(query)) ++checksum;
        }
        const std::chrono::steady_clock::time_point treeSearchEnd = std::chrono::steady_clock::now();
        result.treeSearchMilliseconds =
            std::chrono::duration<double, std::milli>(treeSearchEnd - treeSearchStart).count();

        const std::chrono::steady_clock::time_point balancedSearchStart = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < queryCount; ++i) {
            const int query = static_cast<int>((i * 104729u) % (count * 2u + 1u));
            if (balancedTree.Find(query)) ++checksum;
        }
        const std::chrono::steady_clock::time_point balancedSearchEnd = std::chrono::steady_clock::now();
        result.balancedTreeSearchMilliseconds =
            std::chrono::duration<double, std::milli>(balancedSearchEnd - balancedSearchStart).count();

        const std::chrono::steady_clock::time_point binarySearchStart = std::chrono::steady_clock::now();
        for (std::size_t i = 0; i < queryCount; ++i) {
            const int query = static_cast<int>((i * 104729u) % (count * 2u + 1u));
            if (BinarySearchContains(sorted, query)) ++checksum;
        }
        const std::chrono::steady_clock::time_point binarySearchEnd = std::chrono::steady_clock::now();
        result.binarySearchMilliseconds =
            std::chrono::duration<double, std::milli>(binarySearchEnd - binarySearchStart).count();
        (void)checksum;
        return result;
    }

    static DynamicArray<BenchmarkResult> RunAll(std::size_t maximumCount = 3000) {
        DynamicArray<BenchmarkResult> results;
        const std::size_t first = maximumCount / 4 == 0 ? 1 : maximumCount / 4;
        const std::size_t second = maximumCount / 2 == 0 ? 1 : maximumCount / 2;
        const std::size_t sizes[3] = {first, second, maximumCount};
        const DatasetOrder orders[3] = {
            DatasetOrder::Ascending, DatasetOrder::Descending, DatasetOrder::Random
        };
        for (std::size_t s = 0; s < 3; ++s) {
            for (std::size_t o = 0; o < 3; ++o)
                results.Add(Run(sizes[s], orders[o]));
        }
        return results;
    }
};
