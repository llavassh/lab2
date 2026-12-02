#ifndef BINARYSEARCHTREE_HPP
#define BINARYSEARCHTREE_HPP 

#include <memory>
#include <cstddef>
#include <string>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "DynamicArray.hpp"

template <typename T>
class BinarySearchTree {
private:
    struct Node {
        T data;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        Node *threadNext = nullptr;

        Node(const T& value) : data(value), left(nullptr), right(nullptr) {}
    };

    std::unique_ptr<Node> root;
    size_t size = 0;

    Node *threadHead = nullptr;
    struct ThreadContext {
        Node* prev = nullptr;
        Node* head = nullptr;
    };

    struct Format {
        std::string order;
        char valueStart;
        char valueEnd;
        char leftStart;
        char leftEnd;
        char rightStart;
        char rightEnd;
    };

    int Compare(const T& a, const T& b) const {
        if (a < b) {
            return -1;
        }
        if (a > b) {
            return 1;
        }
        return 0;
    }

    template <typename Action, typename Context>
    void TraverseKLR(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        action(node, context);
        TraverseKLR(node->left.get(), action, context);
        TraverseKLR(node->right.get(), action, context);
    }

    template <typename Action, typename Context>
    void TraverseKRL(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        action(node, context);
        TraverseKRL(node->right.get(), action, context);
        TraverseKRL(node->left.get(), action, context);
    }

    template <typename Action, typename Context>
    void TraverseLKR(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseLKR(node->left.get(), action, context);
        action(node, context);
        TraverseLKR(node->right.get(), action, context);
    }

    template <typename Action, typename Context>
    void TraverseRKL(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseRKL(node->right.get(), action, context);
        action(node, context);
        TraverseRKL(node->left.get(), action, context);
    }

    template <typename Action, typename Context>
    void TraverseLRK(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseLRK(node->left.get(), action, context);
        TraverseLRK(node->right.get(), action, context);
        action(node, context);
    }

    template <typename Action, typename Context> 
    void TraverseRLK(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseRLK(node->right.get(), action, context);
        TraverseRLK(node->left.get(), action, context);
        action(node, context);
    } 

    static void AddToArray(Node* node, DynamicArray<T>& array) {
        array.Add(node->data);
    }

    static void AddToThread(Node* node, ThreadContext& context) {
        node->threadNext = nullptr;

        if (context.head == nullptr) {
            context.head = node;
        }
        if (context.prev != nullptr) {
            context.prev->threadNext = node;
        }
        
        context.prev = node;
    }

    size_t Height(Node* node) {
        if (node == nullptr) {
            return 0;
        }
        size_t leftHeight = Height(node->left.get());
        size_t rightHeight = Height(node->right.get());
        return (leftHeight > rightHeight) ? (1 + leftHeight) : (1 + rightHeight);
    }

    std::unique_ptr<Node> BuildBalancedTree(const DynamicArray<T>& array, size_t start, size_t end) {
        if (start == end)
            return nullptr;
        size_t middle = start + (end - start) / 2;
        std::unique_ptr<Node> node = std::make_unique<Node>(array.Get(middle));
        node->left = BuildBalancedTree(array, start, middle);
        node->right = BuildBalancedTree(array, middle + 1, end);
        return node;
    }

    bool IsBalancedNode(Node *node) {
        if (node == nullptr) {
            return true;
        }
        size_t leftHeight = Height(node->left.get());
        size_t rightHeight = Height(node->right.get());
        if (leftHeight > rightHeight + 1 || rightHeight > leftHeight + 1) {
            return false;
        }
        return IsBalancedNode(node->left.get()) && IsBalancedNode(node->right.get());
    }

    Format ParseFormat(const std::string& format) {
        Format result{};

        bool hasK = false;
        bool hasL = false;
        bool hasR = false;

        for (size_t i = 0; i < format.size(); i++) {
            if (format[i] == 'K' || format[i] == 'L' || format[i] == 'R') {
                if (i == 0 || i + 1 >= format.size()) {
                    throw std::invalid_argument("Invalid format");
                }

                if (format[i] == 'K') {
                    if (hasK)
                        throw std::invalid_argument("Duplicate K");

                    hasK = true;
                    result.order += 'K';
                    result.valueStart = format[i - 1];
                    result.valueEnd = format[i + 1];
                }
                else if (format[i] == 'L') {
                    if (hasL)
                        throw std::invalid_argument("Duplicate L");

                    hasL = true;
                    result.order += 'L';
                    result.leftStart = format[i - 1];
                    result.leftEnd = format[i + 1];
                }
                else if (format[i] == 'R') {
                    if (hasR)
                        throw std::invalid_argument("Duplicate R");

                    hasR = true;
                    result.order += 'R';
                    result.rightStart = format[i - 1];
                    result.rightEnd = format[i + 1];
                }
            }
        }

        if (!hasK || !hasL || !hasR)
            throw std::invalid_argument("Format must contain K, L and R");

        return result;
    }

    std::string Serialize(Node* node, const Format& format) {
        if (node == nullptr) {
            return "";
        }

        std::string result;

        for (size_t i = 0; i < format.order.size(); i++) {
            if (format.order[i] == 'K') {
                result += format.valueStart;

                std::ostringstream stream;
                stream << node->data;
                result += stream.str();

                result += format.valueEnd;
            }
            else if (format.order[i] == 'L') {
                result += format.leftStart;
                result += Serialize(node->left.get(), format);
                result += format.leftEnd;
            }
            else if (format.order[i] == 'R') {
                result += format.rightStart;
                result += Serialize(node->right.get(), format);
                result += format.rightEnd;
            }
        }

        return result;
    }

    T DeserializeValue(const std::string &str, size_t &pos, const Format& format) {
        if (pos >= str.size())
            throw std::runtime_error("Unexpected end of string");
        if (str[pos] != format.valueStart)
            throw std::runtime_error("Invalid value start");
        pos++;
        size_t end = str.find(format.valueEnd, pos);
        if (end == std::string::npos)
            throw std::runtime_error("Invalid value end");
        std::string value = str.substr(pos, end - pos);

        std::istringstream stream(value);
        T result;
        if (!(stream >> result)) 
            throw std::runtime_error("Invalid value");
        pos = end + 1;
        return result;
    }

    std::unique_ptr<Node> Deserialize(const std::string &str, size_t &pos, const Format &format, size_t &count) {
        std::unique_ptr<Node> node;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;
        if (pos >= str.size())
            throw std::runtime_error("Unexpected end of string");
        for (size_t i = 0; i < format.order.size(); i++) {
            if (format.order[i] == 'K') {
                node = std::make_unique<Node>(DeserializeValue(str, pos, format));
            }
            else if (format.order[i] == 'L') {
                if (pos >= str.size())
                    throw std::runtime_error("Unexpected end of string");

                if (str[pos] != format.leftStart)
                    throw std::runtime_error("Invalid left start");

                pos++;

                if (pos >= str.size())
                    throw std::runtime_error("Unexpected end of string");

                if (str[pos] == format.leftEnd) {
                    left = nullptr;
                    pos++;
                }
                else {
                    left = Deserialize(str, pos, format, count);

                    if (pos >= str.size())
                        throw std::runtime_error("Unexpected end of string");

                    if (str[pos] != format.leftEnd)
                        throw std::runtime_error("Invalid left end");

                    pos++;
                }
            }
            else if (format.order[i] == 'R') {
                if (pos >= str.size())
                    throw std::runtime_error("Unexpected end of string");

                if (str[pos] != format.rightStart)
                    throw std::runtime_error("Invalid right start");

                pos++;

                if (pos >= str.size())
                    throw std::runtime_error("Unexpected end of string");

                if (str[pos] == format.rightEnd) {
                    right = nullptr;
                    pos++;
                }
                else {
                    right = Deserialize(str, pos, format, count);

                    if (pos >= str.size())
                        throw std::runtime_error("Unexpected end of string");

                    if (str[pos] != format.rightEnd)
                        throw std::runtime_error("Invalid right end");

                    pos++;
                }
            }
        }
        count++;
        node->left = std::move(left);
        node->right = std::move(right);
        return node;
    }

    std::unique_ptr<Node> CopyNode(Node* node, size_t& size) {
        if (node == nullptr) {
            return nullptr;
        }
        std::unique_ptr<Node> copy = std::make_unique<Node>(node->data);
        size++;
        copy->left = CopyNode(node->left.get(), size);
        copy->right = CopyNode(node->right.get(), size);
        return copy;
    }

    bool IsIncluded(const Node* big, const Node* small) {
        if (!small) {
            return true;
        }
        if (!big) {
            return false;
        }
        if (big->data != small->data) {
            return false;
        }
        return IsIncluded(big->left.get(), small->left.get()) && IsIncluded(big->right.get(), small->right.get());
    }

public:

    bool Insert(const T& item) {
        Node* current = root.get();
        if (current == nullptr) {
            root = std::make_unique<Node>(item);
            size++;
            threadHead = nullptr;
            return true;
        }
        while (current != nullptr) {
            int compare = Compare(current->data, item);
            if (compare == 1) {
                if (current->left == nullptr) {
                    current->left = std::make_unique<Node>(item);
                    size++;
                    threadHead = nullptr;
                    return true;
                }
                current = current->left.get();
            }
            else if (compare == -1) {
                if (current->right == nullptr) {
                    current->right = std::make_unique<Node>(item);
                    size++;
                    threadHead = nullptr;
                    return true;
                }
                current = current->right.get();
            }
            else {
                return false;
            }
        }
        return false;
    }

    bool Find(const T& item) const {
        Node *current = root.get();
        while (current != nullptr) {
            int compare = Compare(current->data, item);
            if (compare == 1) {
                current = current->left.get();
            }
            else if (compare == -1) {
                current = current->right.get();
            }
            else if (compare == 0) {
                return true;
            }
        }
        return false;
    }

    bool Remove(const T& item) {
        std::unique_ptr<Node> *link = &root;
        Node *current = link->get();
        while (current != nullptr) {
            int compare = Compare(current->data, item);
            if (compare == 1) {
                link = &(current->left);
                current = link->get();
            }
            else if (compare == -1) {
                link = &(current->right);
                current = link->get();
            }
            else if (compare == 0) {
                if (current->left == nullptr && current->right == nullptr) {
                    link->reset();
                    size--;
                    threadHead = nullptr;
                    return true;
                }
                else if (current->left != nullptr && current->right == nullptr) {
                    *link = std::move(current->left);
                    size--;
                    threadHead = nullptr;
                    return true;
                }
                else if (current->left == nullptr && current->right != nullptr) {
                    *link = std::move(current->right);
                    size--;
                    threadHead = nullptr;
                    return true;
                }
                else {
                    std::unique_ptr<Node>* currentLink = &current->right;
                    current = current->right.get();
                    while (current->left != nullptr) {
                        currentLink = &(current->left);
                        current = currentLink->get();
                    }
                    (*link)->data = (*currentLink)->data;
                    *currentLink = std::move(current->right);
                    size--;
                    threadHead = nullptr;
                    return true;
                }
            }
        }
        return false;
    }

    size_t GetSize() const {
        return size;
    }

    bool IsEmpty() const {
        return size == 0;
    }

    template <typename Action, typename Context>
    void Traverse(const std::string& order, Action action, Context& context) {
        if (order == "KLR") {
            TraverseKLR(root.get(), action, context);
        }
        else if (order == "KRL") {
            TraverseKRL(root.get(), action, context);
        }
        else if (order == "LKR") {
            TraverseLKR(root.get(), action, context);
        }
        else if (order == "RKL") {
            TraverseRKL(root.get(), action, context);
        }
        else if (order == "LRK") {
            TraverseLRK(root.get(), action, context);
        }
        else if (order == "RLK") {
            TraverseRLK(root.get(), action, context);
        }
        else {
            throw std::invalid_argument("Invalid traversal order");
        }
    }

    BinarySearchTree<T> Where(bool (*predicate)(const T&)) {
        BinarySearchTree<T> result;
        DynamicArray<T> array;
        Traverse("KLR", AddToArray, array);
        for (size_t i = 0; i < array.GetSize(); i++) {
            if (predicate(array.Get(i))) {
                result.Insert(array.Get(i));
            }
        }
        return result;
    }

    BinarySearchTree<T> Map(T (*func)(const T&)) {
        BinarySearchTree<T> result;
        DynamicArray<T> array;
        Traverse("KLR", AddToArray, array);
        for (size_t i = 0; i < array.GetSize(); i++) {
            result.Insert(func(array.Get(i)));
        }
        return result;
    }

    T Reduce(T initial, T (*func)(const T&, const T&)) {
        DynamicArray<T> array;
        Traverse("KLR", AddToArray, array);
        for (size_t i = 0; i < array.GetSize(); i++) {
            initial = func(initial, array.Get(i));
        }
        return initial;
    }

    BinarySearchTree<T> Balance() {
        BinarySearchTree<T> result;
        DynamicArray<T> array;
        Traverse("LKR", AddToArray, array);
        result.root = BuildBalancedTree(array, 0, array.GetSize());
        result.size = array.GetSize();
        return result;
    }

    bool IsBalanced() {
        return IsBalancedNode(root.get());
    }

    void Thread(const std::string& order) {
        ThreadContext context;
        Traverse(order, AddToThread, context);
        threadHead = context.head;
    }

    template <typename Action, typename Context>
    void TraverseThreaded(Action action, Context& context) {
        Node *current = threadHead;
        while (current != nullptr) {
            action(current->data, context);
            current = current->threadNext;
        }
    }

    template <typename Action, typename Context>
    void ThreadAndTraverse(const std::string& order, Action action, Context& context) {
        Thread(order);
        TraverseThreaded(action, context);
    }

    std::string ToString(const std::string& format) {
        Format parsedFormat = ParseFormat(format);
        return Serialize(root.get(), parsedFormat);
    }

    void FromString(const std::string& str, const std::string& format) {
        Format parsedFormat = ParseFormat(format);

        if (str.empty()) {
            root = nullptr;
            size = 0;
            threadHead = nullptr;
            return;
        }

        size_t pos = 0;
        size_t count = 0;

        auto newRoot = Deserialize(str, pos, parsedFormat, count);

        if (pos != str.size())
            throw std::runtime_error("Unexpected characters");

        root = std::move(newRoot);
        size = count;
        threadHead = nullptr;
    }

    BinarySearchTree<T> CreateSubTree(const T& item) {
        BinarySearchTree<T> result;
        Node *current = root.get();
        while (current != nullptr) {
            int compare = Compare(current->data, item);
            if (compare == 1) {
                current = current->left.get();
            }
            else if (compare == -1) {
                current = current->right.get();
            }
            else if (compare == 0) {
                result.root = CopyNode(current, result.size);
                return result;
            }
        }
        return result;
    }

    bool FindSubTree(const BinarySearchTree<T>& subTree) {
        if (subTree.root == nullptr)
            return true;
        Node *current = root.get();
        while (current != nullptr) {
            int compare = Compare(current->data, subTree.root->data);
            if (compare == 1) {
                current = current->left.get();
            }
            else if (compare == -1) {
                current = current->right.get();
            }
            else if (compare == 0) {
                return IsIncluded(current, subTree.root.get());
            }
        }
        return false;
    }
};

#endif