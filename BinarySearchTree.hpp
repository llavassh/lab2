#ifndef BINARYSEARCHTREE_HPP
#define BINARYSEARCHTREE_HPP 

#include <cstddef>
#include <string>
#include <sstream>
#include <stdexcept>

#include "DynamicArray.hpp"
#include "Format.hpp"

template <typename T>
class BinarySearchTree {
protected:
    struct Node {
        T data;
        Node* left = nullptr;
        Node* right = nullptr;
        bool leftIsThread = false;
        bool rightIsThread = false;

        Node(const T& value) : data(value) {}
    };

    Node* root = nullptr;
    size_t size = 0;

    void Destroy(Node* node) {
        if (node == nullptr) {
            return;
        }
        if (!node->leftIsThread) {
            Destroy(node->left);
        }
        if (!node->rightIsThread) {
            Destroy(node->right);
        }
        delete node;
    }

    Node* CopyNode(Node* node, size_t& count) {
        if (node == nullptr) {
            return nullptr;
        }
        Node* copy = new Node(node->data);
        copy->left = node->leftIsThread ? nullptr : CopyNode(node->left, count);
        copy->right = node->rightIsThread ? nullptr : CopyNode(node->right, count);
        count++;
        return copy;
    }

    void ClearThreads(Node* node) {
        if (node == nullptr) {
            return;
        }
        if (node->leftIsThread) {
            node->left = nullptr;
            node->leftIsThread = false;
        }
        else {
            ClearThreads(node->left);
        }
        if (node->rightIsThread) {
            node->right = nullptr;
            node->rightIsThread = false;
        }
        else {
            ClearThreads(node->right);
        }
    }

    void ClearThreads() {
        ClearThreads(root);
    }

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
        action(node->data, context);
        TraverseKLR(node->leftIsThread ? nullptr : node->left, action, context);
        TraverseKLR(node->rightIsThread ? nullptr : node->right, action, context);
    }

    template <typename Action, typename Context>
    void TraverseKRL(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        action(node->data, context);
        TraverseKRL(node->rightIsThread ? nullptr : node->right, action, context);
        TraverseKRL(node->leftIsThread ? nullptr : node->left, action, context);
    }

    template <typename Action, typename Context>
    void TraverseLKR(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseLKR(node->leftIsThread ? nullptr : node->left, action, context);
        action(node->data, context);
        TraverseLKR(node->rightIsThread ? nullptr : node->right, action, context);
    }

    template <typename Action, typename Context>
    void TraverseRKL(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseRKL(node->rightIsThread ? nullptr : node->right, action, context);
        action(node->data, context);
        TraverseRKL(node->leftIsThread ? nullptr : node->left, action, context);
    }

    template <typename Action, typename Context>
    void TraverseLRK(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseLRK(node->leftIsThread ? nullptr : node->left, action, context);
        TraverseLRK(node->rightIsThread ? nullptr : node->right, action, context);
        action(node->data, context);
    }

    template <typename Action, typename Context> 
    void TraverseRLK(Node* node, Action action, Context& context) {
        if (node == nullptr) {
            return;
        }
        TraverseRLK(node->rightIsThread ? nullptr : node->right, action, context);
        TraverseRLK(node->leftIsThread ? nullptr : node->left, action, context);
        action(node->data, context);
    } 

    static void AddToArray(const T& value, DynamicArray<T>& array) {
        array.Add(value);
    }

    size_t Height(Node* node) {
        if (node == nullptr) {
            return 0;
        }
        size_t leftHeight = Height(node->leftIsThread ? nullptr : node->left);
        size_t rightHeight = Height(node->rightIsThread ? nullptr : node->right);
        return (leftHeight > rightHeight) ? (1 + leftHeight) : (1 + rightHeight);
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
                result += Serialize(node->leftIsThread ? nullptr : node->left, format);
                result += format.leftEnd;
            }
            else if (format.order[i] == 'R') {
                result += format.rightStart;
                result += Serialize(node->rightIsThread ? nullptr : node->right, format);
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

    Node* Deserialize(const std::string &str, size_t &pos, const Format &format, size_t &count) {
        Node* node = nullptr;
        Node* left = nullptr;
        Node* right = nullptr;
        if (pos >= str.size())
            throw std::runtime_error("Unexpected end of string");
        for (size_t i = 0; i < format.order.size(); i++) {
            if (format.order[i] == 'K') {
                node = new Node(DeserializeValue(str, pos, format));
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
        node->left = left;
        node->right = right;
        return node;
    }


    void ThreadNodes(Node* node, Node*& previous) {
        if (node == nullptr) {
            return;
        }

        if (node->left != nullptr && !node->leftIsThread) {
            ThreadNodes(node->left, previous);
        }
        else {
            node->left = previous;
            node->leftIsThread = true;
        }

        if (previous != nullptr && (previous->right == nullptr || previous->rightIsThread)) {
            previous->right = node;
            previous->rightIsThread = true;
        }
        previous = node;

        if (node->right != nullptr && !node->rightIsThread) {
            ThreadNodes(node->right, previous);
        }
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
        return IsIncluded(big->leftIsThread ? nullptr : big->left, small->leftIsThread ? nullptr : small->left) &&
            IsIncluded(big->rightIsThread ? nullptr : big->right, small->rightIsThread ? nullptr : small->right);
    }

public:
    BinarySearchTree() = default;

    BinarySearchTree(const BinarySearchTree& other) {
        root = CopyNode(other.root, size);
    }

    BinarySearchTree(BinarySearchTree&& other) noexcept : root(other.root), size(other.size) {
        other.root = nullptr;
        other.size = 0;
    }

    BinarySearchTree& operator=(const BinarySearchTree& other) {
        if (this != &other) {
            size_t newSize = 0;
            Node* newRoot = CopyNode(other.root, newSize);
            Destroy(root);
            root = newRoot;
            size = newSize;
        }
        return *this;
    }

    BinarySearchTree& operator=(BinarySearchTree&& other) noexcept {
        if (this != &other) {
            Destroy(root);
            root = other.root;
            size = other.size;
            other.root = nullptr;
            other.size = 0;
        }
        return *this;
    }

    virtual ~BinarySearchTree() {
        Destroy(root);
    }

    virtual bool Insert(const T& item) {
        ClearThreads();
        Node** link = &root;
        while (*link != nullptr) {
            int compare = Compare((*link)->data, item);
            if (compare == 1) {
                link = &(*link)->left;
            }
            else if (compare == -1) {
                link = &(*link)->right;
            }
            else {
                return false;
            }
        }
        *link = new Node(item);
        size++;
        return true;
    }

    bool Find(const T& item) const {
        Node *current = root;
        while (current != nullptr) {
            int compare = Compare(current->data, item);
            if (compare == 1) {
                current = current->leftIsThread ? nullptr : current->left;
            }
            else if (compare == -1) {
                current = current->rightIsThread ? nullptr : current->right;
            }
            else if (compare == 0) {
                return true;
            }
        }
        return false;
    }

    virtual bool Remove(const T& item) {
        ClearThreads();
        Node** link = &root;
        Node* current = *link;
        while (current != nullptr) {
            int compare = Compare(current->data, item);
            if (compare == 1) {
                link = &current->left;
                current = *link;
            }
            else if (compare == -1) {
                link = &current->right;
                current = *link;
            }
            else {
                if (current->left == nullptr) {
                    *link = current->right;
                }
                else if (current->right == nullptr) {
                    *link = current->left;
                }
                else {
                    Node** successorLink = &current->right;
                    while ((*successorLink)->left != nullptr) {
                        successorLink = &(*successorLink)->left;
                    }
                    Node* successor = *successorLink;
                    current->data = successor->data;
                    *successorLink = successor->right;
                    delete successor;
                    size--;
                    return true;
                }
                delete current;
                size--;
                return true;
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
            TraverseKLR(root, action, context);
        }
        else if (order == "KRL") {
            TraverseKRL(root, action, context);
        }
        else if (order == "LKR") {
            TraverseLKR(root, action, context);
        }
        else if (order == "RKL") {
            TraverseRKL(root, action, context);
        }
        else if (order == "LRK") {
            TraverseLRK(root, action, context);
        }
        else if (order == "RLK") {
            TraverseRLK(root, action, context);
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

    void Thread() {
        ClearThreads();
        Node* previous = nullptr;
        ThreadNodes(root, previous);
        if (previous != nullptr && previous->right == nullptr) {
            previous->rightIsThread = true;
        }
    }

    template <typename Action, typename Context>
    void TraverseThreaded(Action action, Context& context) {
        Node* current = root;
        if (current == nullptr) {
            return;
        }

        while (current->left != nullptr && !current->leftIsThread) {
            current = current->left;
        }

        while (current != nullptr) {
            action(current->data, context);

            if (current->rightIsThread) {
                current = current->right;
            }
            else {
                current = current->right;
                while (current != nullptr && current->left != nullptr && !current->leftIsThread) {
                    current = current->left;
                }
            }
        }
    }

    template <typename Action, typename Context>
    void ThreadAndTraverse(Action action, Context& context) {
        Thread();
        TraverseThreaded(action, context);
    }

    std::string ToString(const std::string& format) {
        Format parsedFormat = Format::Parse(format);
        return Serialize(root, parsedFormat);
    }

    void FromString(const std::string& str, const std::string& format) {
        Format parsedFormat = Format::Parse(format);

        if (str.empty()) {
            Destroy(root);
            root = nullptr;
            size = 0;
            return;
        }

        size_t pos = 0;
        size_t count = 0;

        auto newRoot = Deserialize(str, pos, parsedFormat, count);

        if (pos != str.size()) {
            Destroy(newRoot);
            throw std::runtime_error("Unexpected characters");
        }

        Destroy(root); 
        root = newRoot;
        size = count;
    }

    BinarySearchTree<T> CreateSubTree(const T& item) {
        BinarySearchTree<T> result;
        Node *current = root;
        while (current != nullptr) {
            int compare = Compare(current->data, item);
            if (compare == 1) {
                current = current->leftIsThread ? nullptr : current->left;
            }
            else if (compare == -1) {
                current = current->rightIsThread ? nullptr : current->right;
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
        Node *current = root;
        while (current != nullptr) {
            int compare = Compare(current->data, subTree.root->data);
            if (compare == 1) {
                current = current->leftIsThread ? nullptr : current->left;
            }
            else if (compare == -1) {
                current = current->rightIsThread ? nullptr : current->right;
            }
            else if (compare == 0) {
                return IsIncluded(current, subTree.root);
            }
        }
        return false;
    }
};

#endif