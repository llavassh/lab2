#pragma once
#include <cstddef>

// Контракт IDictionary из методических указаний.
template <class TKey, class TElement>
class IDictionary {
public:
    virtual ~IDictionary() = default;
    virtual std::size_t GetCount() const = 0;
    virtual std::size_t GetCapacity() const = 0;
    virtual TElement& Get(const TKey& key) = 0;
    virtual const TElement& Get(const TKey& key) const = 0;
    virtual bool ContainsKey(const TKey& key) const = 0;
    virtual void Add(const TKey& key, const TElement& element) = 0;
    virtual void Remove(const TKey& key) = 0;
};
