#pragma once

template <typename K, typename V>
class BST {
private:
    struct Node {
        K key;
        V* value;
        Node* left;
        Node* right;

        Node(const K& k, V* v) : key(k), value(v), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int nodeCount;

    // Sorted insertions can produce a single chain, making recursion depth proportional to the
    // number of records.
    Node* insertNode(Node* node, const K& key, V* value, bool& inserted) {
        if (node == nullptr) {
            inserted = true;
            ++nodeCount;
            return new Node(key, value);
        }

        // Equality leaves the existing record in place. A caller supplying a different pointer
        // retains it on failure.
        if (key < node->key)
            node->left = insertNode(node->left, key, value, inserted);
        else if (key > node->key)
            node->right = insertNode(node->right, key, value, inserted);

        return node;
    }

    static Node* detachMin(Node* node, Node*& smallest) {
        if (node->left == nullptr) {
            smallest = node;
            // The minimum has no left child. Its right child fills the gap left by detaching it.
            // The minimum has no left child. Its right subtree fills the gap left after
            // detaching it.
            Node* remaining = node->right;
            node->right = nullptr;
            return remaining;
        }

        // Reattach the remaining subtree on the way back up so ancestors retain every key
        // except the detached minimum.
        node->left = detachMin(node->left, smallest);
        return node;
    }

    Node* removeNode(Node* node, const K& key, bool& removed) {
        // A search that reaches an empty branch leaves the removal flag and tree size
        // untouched.
        if (node == nullptr)
            return nullptr;

        if (key < node->key) {
            node->left = removeNode(node->left, key, removed);
            return node;
        }

        if (key > node->key) {
            node->right = removeNode(node->right, key, removed);
            return node;
        }

        removed = true;
        // A two-child removal moves the successor into this position. Detaching that successor
        // costs no second decrement.
        --nodeCount;

        // Case 1 and 2: zero or one child.
        if (node->left == nullptr || node->right == nullptr) {

            Node* child = node->left != nullptr ? node->left : node->right;

            delete node->value;
            delete node;
            return child;
        }

        // Case 3: two children.
        Node* successor = nullptr;
        // The least key in the right subtree exceeds every key on the left, preserving the
        // search order after replacement.
        node->right = detachMin(node->right, successor);

        delete node->value;

        // Move the successor pointer, not the Incident.
        node->key = successor->key;
        node->value = successor->value;

        // The replacement node now references the surviving record. Only
        // the detached wrapper can be freed without invalidating other indexes.
        delete successor;
        return node;
    }

    template <typename Visitor>
    // Visiting the left subtree before the current node yields increasing keys.
    static void traverseInOrder(const Node* node, Visitor& visit) {
        if (node == nullptr)
            return;

        traverseInOrder(node->left, visit);
        visit(node->key, node->value);
        traverseInOrder(node->right, visit);
    }

    template <typename Visitor>
    static void traversePreOrder(const Node* node, Visitor& visit) {
        if (node == nullptr)
            return;

        // Recording the root before either subtree makes different insertion
        // shapes visible even when their sorted key lists are identical.
        visit(node->key, node->value);
        traversePreOrder(node->left, visit);
        traversePreOrder(node->right, visit);
    }

    static void destroy(Node* node) {
        if (node == nullptr)
            return;

        destroy(node->left);
        destroy(node->right);

        // Destruction owns two allocations per entry because the node stores its record
        // through a pointer.
        delete node->value;
        delete node;
    }

public:
    BST() : root(nullptr), nodeCount(0) {}

    ~BST() {
        destroy(root);
    }

    // Copying the root pointer would make two trees responsible for destroying the same
    // records.
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    // Ownership transfers only on successful insertion.
    bool insert(const K& key, V* value) {
        bool inserted = false;
        root = insertNode(root, key, value, inserted);
        return inserted;
    }

    // The const qualifier protects the search structure. The returned pointer still permits
    // updates to the stored record.
    V* find(const K& key) const {
        Node* current = root;

        while (current != nullptr) {
            if (key == current->key)
                return current->value;

            current = key < current->key ? current->left : current->right;
        }

        return nullptr;
    }

    bool remove(const K& key) {
        bool removed = false;
        // Deleting the root can return its only child or an empty tree. Capture the
        // replacement just as a parent would.
        root = removeNode(root, key, removed);
        return removed;
    }

    int size() const {
        return nodeCount;
    }

    template <typename Visitor>
    void inOrder(Visitor visit) const {
        traverseInOrder(root, visit);
    }

    template <typename Visitor>
    void preOrder(Visitor visit) const {
        traversePreOrder(root, visit);
    }
};
