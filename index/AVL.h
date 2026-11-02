#pragma once

template <typename K, typename V>
class AVL {
private:
    struct Node {
        K key;
        V value;
        int height;
        Node* left;
        Node* right;

        Node(const K& k, const V& v)
            : key(k), value(v), height(1), left(nullptr), right(nullptr) {}
    };

    Node* root;
    int nodeCount;

    static int nodeHeight(const Node* node) {
        // Empty subtrees count as zero, so a leaf has height one and equal child heights give
        // balance zero.
        return node == nullptr ? 0 : node->height;
    }

    static void updateHeight(Node* node) {
        int leftHeight = nodeHeight(node->left);
        int rightHeight = nodeHeight(node->right);

        // A node extends the longer child path by one level, including the leaf case where
        // both child heights are zero.
        node->height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
    }

    static int balanceFactor(const Node* node) {
        // Positive balance means the left subtree is taller. A difference of one needs no
        // rotation.
        return nodeHeight(node->left) - nodeHeight(node->right);
    }

    static Node* rotateRight(Node* y) {
        Node* x = y->left;
        Node* middle = x->right;

        // Every key in middle falls between x and y. Moving that subtree
        // from the right of x to the left of y preserves the in-order sequence.
        x->right = y;
        y->left = middle;

        updateHeight(y);
        updateHeight(x);

        // Return the promoted node so the caller can reconnect this entire subtree through its
        // new root.
        return x;
    }

    static Node* rotateLeft(Node* x) {
        Node* y = x->right;
        Node* middle = y->left;

        y->left = x;
        x->right = middle;

        // Update the lower node before the new root uses its height.
        updateHeight(x);
        updateHeight(y);

        return y;
    }

    Node* insertNode(Node* node, const K& key, const V& value, bool& inserted) {
        // Only reaching a missing child marks an insertion. An equal key leaves the original
        // value and count intact.
        if (node == nullptr) {
            inserted = true;
            ++nodeCount;
            return new Node(key, value);
        }

        if (key < node->key)
            node->left = insertNode(node->left, key, value, inserted);
        else if (key > node->key)
            node->right = insertNode(node->right, key, value, inserted);
        else
            return node;

        // The recursive call may have rotated a child. Read both heights from the newly
        // attached subtrees.
        updateHeight(node);
        int balance = balanceFactor(node);

        // A height difference above one guarantees a left child exists before the rotation
        // code inspects its key.
        if (balance > 1) {
            // A key inserted to the right of the left child forms a bend.
            // Rotate that child first so the root rotation handles a straight chain.
            if (key > node->left->key)
                node->left = rotateLeft(node->left);

            return rotateRight(node);
        }

        if (balance < -1) {
            // For insertions 10, 30, 20, promote 20 above 30 before rotating it to the root.
            if (key < node->right->key)
                node->right = rotateRight(node->right);

            return rotateLeft(node);
        }

        return node;
    }

    template <typename Visitor>
    static void traverseInOrder(const Node* node, Visitor& visit) {
        if (node == nullptr)
            return;

        // Visiting the left subtree first preserves ascending key order even when insertion
        // has rotated the tree.
        traverseInOrder(node->left, visit);
        visit(node->key, node->value);
        traverseInOrder(node->right, visit);
    }

    template <typename Visitor>
    static void traversePreOrder(const Node* node, Visitor& visit) {
        if (node == nullptr)
            return;

        // Visiting the parent first exposes differences in shape between trees with identical
        // sorted keys.
        visit(node->key, node->value);
        traversePreOrder(node->left, visit);
        traversePreOrder(node->right, visit);
    }

    static void destroy(Node* node) {
        if (node == nullptr)
            return;

        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    AVL() : root(nullptr), nodeCount(0) {}

    ~AVL() {
        destroy(root);
    }

    // A shallow copy would share the root and cause both destructors to reclaim the same
    // nodes.
    AVL(const AVL&) = delete;
    AVL& operator=(const AVL&) = delete;

    bool insert(const K& key, const V& value) {
        bool inserted = false;
        // A rotation at the top changes which node anchors the tree even when the old root
        // still exists.
        root = insertNode(root, key, value, inserted);
        return inserted;
    }

    // The returned pointer refers to the value stored in the tree node.
    const V* find(const K& key) const {
        const Node* current = root;

        while (current != nullptr) {
            if (key == current->key)
                return &current->value;

            current = key < current->key ? current->left : current->right;
        }

        return nullptr;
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
