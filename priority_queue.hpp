#ifndef SJTU_PRIORITY_QUEUE_HPP
#define SJTU_PRIORITY_QUEUE_HPP

#include <cstddef>
#include <functional>
#include "exceptions.hpp"

namespace sjtu {
/**
 * @brief a container like std::priority_queue which is a heap internal.
 * **Exception Safety**: The `Compare` operation might throw exceptions for certain data.
 * In such cases, any ongoing operation should be terminated, and the priority queue should be restored to its original state before the operation began.
 */
template<typename T, class Compare = std::less<T>>
class priority_queue {
private:
	struct Node {
		T data;
		Node *left;
		Node *right;
		int npl; // null path length

		Node(const T &val) : data(val), left(nullptr), right(nullptr), npl(1) {}
	};

	Node *root;
	size_t nodeCount;
	Compare comp;

	// Helper functions for leftist heap operations
	int getNPL(Node *node) const {
		return node ? node->npl : 0;
	}

	Node* merge(Node *h1, Node *h2) {
		if (!h1) return h2;
		if (!h2) return h1;

		// Ensure h1 has larger priority (smaller value for min-heap, larger for max-heap)
		if (comp(h1->data, h2->data)) {
			std::swap(h1, h2);
		}

		// Recursively merge h2 with h1's right subtree
		h1->right = merge(h1->right, h2);

		// Maintain leftist property
		if (getNPL(h1->left) < getNPL(h1->right)) {
			std::swap(h1->left, h1->right);
		}

		// Update npl
		h1->npl = getNPL(h1->right) + 1;

		return h1;
	}

	void clear(Node *node) {
		if (node) {
			clear(node->left);
			clear(node->right);
			delete node;
		}
	}

	Node* copy(Node *node) {
		if (!node) return nullptr;
		Node *newNode = new Node(node->data);
		newNode->left = copy(node->left);
		newNode->right = copy(node->right);
		newNode->npl = node->npl;
		return newNode;
	}

public:
	/**
	 * @brief default constructor
	 */
	priority_queue() : root(nullptr), nodeCount(0) {}

	/**
	 * @brief copy constructor
	 * @param other the priority_queue to be copied
	 */
	priority_queue(const priority_queue &other) : root(nullptr), nodeCount(0), comp(other.comp) {
		root = copy(other.root);
		nodeCount = other.nodeCount;
	}

	/**
	 * @brief deconstructor
	 */
	~priority_queue() {
		clear(root);
	}

	/**
	 * @brief Assignment operator
	 * @param other the priority_queue to be assigned from
	 * @return a reference to this priority_queue after assignment
	 */
	priority_queue &operator=(const priority_queue &other) {
		if (this != &other) {
			clear(root);
			root = copy(other.root);
			nodeCount = other.nodeCount;
			comp = other.comp;
		}
		return *this;
	}

	/**
	 * @brief get the top element of the priority queue.
	 * @return a reference of the top element.
	 * @throws container_is_empty if empty() returns true
	 */
	const T & top() const {
		if (empty()) {
			throw container_is_empty();
		}
		return root->data;
	}

	/**
	 * @brief push new element to the priority queue.
	 * @param e the element to be pushed
	 */
	void push(const T &e) {
		Node *newNode = new Node(e);

		// Save current state for exception recovery
		Node *oldRoot = root;
		size_t oldCount = nodeCount;

		try {
			root = merge(root, newNode);
			nodeCount++;
		} catch (...) {
			// Restore state on exception
			root = oldRoot;
			nodeCount = oldCount;
			delete newNode;
			throw runtime_error();
		}
	}

	/**
	 * @brief delete the top element from the priority queue.
	 * @throws container_is_empty if empty() returns true
	 */
	void pop() {
		if (empty()) {
			throw container_is_empty();
		}

		Node *oldRoot = root;
		root = merge(root->left, root->right);
		delete oldRoot;
		nodeCount--;
	}

	/**
	 * @brief return the number of elements in the priority queue.
	 * @return the number of elements.
	 */
	size_t size() const {
		return nodeCount;
	}

	/**
	 * @brief check if the container is empty.
	 * @return true if it is empty, false otherwise.
	 */
	bool empty() const {
		return root == nullptr;
	}

	/**
	 * @brief merge another priority_queue into this one.
	 * The other priority_queue will be cleared after merging.
	 * The complexity is at most O(logn).
	 * @param other the priority_queue to be merged.
	 */
	void merge(priority_queue &other) {
		if (this == &other) return;

		// Save both states for exception recovery
		Node *oldRoot = root;
		size_t oldCount = nodeCount;
		Node *otherOldRoot = other.root;
		size_t otherOldCount = other.nodeCount;

		try {
			root = merge(root, other.root);
			nodeCount += other.nodeCount;
			other.root = nullptr;
			other.nodeCount = 0;
		} catch (...) {
			// Restore both queues on exception
			root = oldRoot;
			nodeCount = oldCount;
			other.root = otherOldRoot;
			other.nodeCount = otherOldCount;
			throw runtime_error();
		}
	}
};

}

#endif