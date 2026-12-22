#ifndef AVL_TREE_HPP
#define AVL_TREE_HPP

#include <cstddef>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <type_traits>


enum class TraversalOrder {
	KLP,
	KPL,
	LKP,
	LPK,
	PLK,
	PKL
};

template <typename T>
class AVLTree {
	private:
		struct Node {
			T value;
			Node* left;
			Node* right;
			int height;

			explicit Node(const T& val) : value(val), left(nullptr), right(nullptr), height(1) {}
			explicit Node(T&& val) : value(std::move(val)), left(nullptr), right(nullptr), height(1) {}
		};

		Node* root;
		size_t treeSize;

		const char* orderToSteps(TraversalOrder order) const noexcept {
			switch (order) {
				case TraversalOrder::KLP: return "KLP";
				case TraversalOrder::KPL: return "KPL";
				case TraversalOrder::LKP: return "LKP";
				case TraversalOrder::LPK: return "LPK";
				case TraversalOrder::PLK: return "PLK";
				case TraversalOrder::PKL: return "PKL";
			}
			return "LKP";
		}

		int getHeight(const Node* node) const noexcept {
			return node ? node->height : 0;
		}

		int getBalanceFactor(const Node* node) const noexcept {
			return node ? (getHeight(node->left) - getHeight(node->right)) : 0;
		}

		void updateHeight(Node* node) noexcept {
			if (node) {
				int leftH = getHeight(node->left);
				int rightH = getHeight(node->right);
				node->height = 1 + (leftH > rightH ? leftH : rightH);
			}
		}

		Node* rotateRight(Node* y) noexcept {
			Node* x = y->left;
			Node* t2 = x->right;

			x->right = y;
			y->left = t2;

			updateHeight(y);
			updateHeight(x);

			return x;
		}

		Node* rotateLeft(Node* x) noexcept {
			Node* y = x->right;
			Node* t2 = y->left;

			y->left = x;
			x->right = t2;

			updateHeight(x);
			updateHeight(y);

			return y;
		}

		Node* balance(Node* node) noexcept {
			if (!node) return nullptr;

			updateHeight(node);
			int bf = getBalanceFactor(node);

			if (bf > 1) {
				if (getBalanceFactor(node->left) < 0) {
					node->left = rotateLeft(node->left);
				}
				return rotateRight(node);
			}

			if (bf < -1) {
				if (getBalanceFactor(node->right) > 0) {
					node->right = rotateRight(node->right);
				}
				return rotateLeft(node);
			}

			return node;
		}

		Node* insertNode(Node* node, const T& val, bool& inserted) {
			if (!node) {
				Node* created = new Node(val);
				inserted = true;
				return created;
			}

			if (val < node->value) {
				node->left = insertNode(node->left, val, inserted);
			} else if (node->value < val) {
				node->right = insertNode(node->right, val, inserted);
			} else {
				inserted = false;
				return node;
			}

			return balance(node);
		}

		Node* insertNode(Node* node, T&& val, bool& inserted) {
			if (!node) {
				Node* created = new Node(std::move(val));
				inserted = true;
				return created;
			}

			if (val < node->value) {
				node->left = insertNode(node->left, std::move(val), inserted);
			} else if (node->value < val) {
				node->right = insertNode(node->right, std::move(val), inserted);
			} else {
				inserted = false;
				return node;
			}

			return balance(node);
		}

		Node* findMin(Node* node) const noexcept {
			while (node && node->left) {
				node = node->left;
			}
			return node;
		}

		Node* removeMin(Node* node) noexcept {
			if (!node->left) {
				return node->right;
			}
			node->left = removeMin(node->left);
			return balance(node);
		}

		Node* removeNode(Node* node, const T& val, bool& removed) {
			if (!node) {
				removed = false;
				return nullptr;
			}

			if (val < node->value) {
				node->left = removeNode(node->left, val, removed);
			} else if (node->value < val) {
				node->right = removeNode(node->right, val, removed);
			} else {
				removed = true;
				Node* leftChild = node->left;
				Node* rightChild = node->right;
				delete node;

				if (!rightChild) return leftChild;

				Node* minNode = findMin(rightChild);
				minNode->right = removeMin(rightChild);
				minNode->left = leftChild;
				return balance(minNode);
			}

			return balance(node);
		}

		void destroyTree(Node* node) const noexcept {
			if (node) {
				destroyTree(node->left);
				destroyTree(node->right);
				delete node;
			}
		}

		Node* copyTree(const Node* node, size_t& count) const {
			if (!node) return nullptr;
			Node* newNode = new Node(node->value);
			newNode->height = node->height;
			try {
				newNode->left = copyTree(node->left, count);
				newNode->right = copyTree(node->right, count);
			} catch (...) {
				destroyTree(newNode);
				throw;
			}
			count++;
			return newNode;
		}

		const Node* findNode(const Node* node, const T& val) const {
			const Node* current = node;
			while (current) {
				if (val < current->value) {
					current = current->left;
				} else if (current->value < val) {
					current = current->right;
				} else {
					return current;
				}
			}
			return nullptr;
		}

		bool areEqualTrees(const Node* first, const Node* second) const {
			if (!first && !second) return true;
			if (!first || !second) return false;
			bool equalVal = !(first->value < second->value) && !(second->value < first->value);
			return equalVal && areEqualTrees(first->left, second->left) && areEqualTrees(first->right, second->right);
		}

		template <typename Func>
		void traverseNode(const Node* node, const char* steps, Func& callback) const {
			if (!node) return;
			for (int i = 0; i < 3; i++) {
				if (steps[i] == 'K') {
					callback(node->value);
				} else if (steps[i] == 'L') {
					traverseNode(node->left, steps, callback);
				} else if (steps[i] == 'P') {
					traverseNode(node->right, steps, callback);
				}
			}
		}

		void printHelper(const Node* node, const std::string& prefix, bool isLeft, std::ostream& os, bool useColor) const {
			if (!node) return;
			printHelper(node->right, prefix + (isLeft ? "│   " : "    "), false, os, useColor);
			os << prefix << (isLeft ? "└── " : "┌── ")
			   << (useColor ? "\033[32m" : "") << node->value << (useColor ? "\033[0m" : "")
			   << " (h=" << node->height << ")\n";
			printHelper(node->left, prefix + (isLeft ? "    " : "│   "), true, os, useColor);
		}

	public:
		AVLTree() noexcept : root(nullptr), treeSize(0) {}

		AVLTree(const AVLTree& other) : root(nullptr), treeSize(0) {
			root = copyTree(other.root, treeSize);
		}

		AVLTree(AVLTree&& other) noexcept : root(other.root), treeSize(other.treeSize) {
			other.root = nullptr;
			other.treeSize = 0;
		}

		AVLTree& operator=(const AVLTree& other) {
			if (this != &other) {
				AVLTree temp(other);
				std::swap(root, temp.root);
				std::swap(treeSize, temp.treeSize);
			}
			return *this;
		}

		AVLTree& operator=(AVLTree&& other) noexcept {
			if (this != &other) {
				clear();
				root = other.root;
				treeSize = other.treeSize;
				other.root = nullptr;
				other.treeSize = 0;
			}
			return *this;
		}

		~AVLTree() noexcept {
			clear();
		}

		bool insert(const T& val) {
			bool inserted = false;
			root = insertNode(root, val, inserted);
			if (inserted) treeSize++;
			return inserted;
		}

		bool insert(T&& val) {
			bool inserted = false;
			root = insertNode(root, std::move(val), inserted);
			if (inserted) treeSize++;
			return inserted;
		}

		bool remove(const T& val) {
			bool removed = false;
			root = removeNode(root, val, removed);
			if (removed) treeSize--;
			return removed;
		}

		bool contains(const T& val) const {
			return findNode(root, val) != nullptr;
		}

		size_t size() const noexcept {
			return treeSize;
		}

		bool empty() const noexcept {
			return treeSize == 0;
		}

		void clear() noexcept {
			destroyTree(root);
			root = nullptr;
			treeSize = 0;
		}

		bool operator==(const AVLTree& other) const {
			if (treeSize != other.treeSize) return false;
			return areEqualTrees(root, other.root);
		}

		bool operator!=(const AVLTree& other) const {
			return !(*this == other);
		}

		template <typename Func>
		void traverse(TraversalOrder order, Func callback) const {
			traverseNode(root, orderToSteps(order), callback);
		}

		int height() const noexcept {
			return getHeight(root);
		}

		template <typename Func>
		auto map(Func func) const {
			using ResultType = std::decay_t<std::invoke_result_t<Func&, const T&>>;
			AVLTree<ResultType> result;
			traverse(TraversalOrder::LKP, [&](const T& val) {
				result.insert(func(val));
			});
			return result;
		}

		template <typename Func>
		AVLTree where(Func pred) const {
			AVLTree result;
			traverse(TraversalOrder::LKP, [&](const T& val) {
				if (pred(val)) result.insert(val);
			});
			return result;
		}

		template <typename Func, typename Acc>
		Acc reduce(Func func, Acc startVal) const {
			if (!root) throw std::runtime_error("Empty tree");
			Acc acc = startVal;
			traverse(TraversalOrder::LKP, [&](const T& val) {
				acc = func(val, acc);
			});
			return acc;
		}

		AVLTree extractSubtree(const T& val) const {
			const Node* sub = findNode(root, val);
			if (!sub) throw std::invalid_argument("Element not found");
			AVLTree result;
			size_t copiedCount = 0;
			result.root = copyTree(sub, copiedCount);
			result.treeSize = copiedCount;
			return result;
		}

		bool containsSubtree(const AVLTree& sub) const {
			if (!sub.root) return true;
			const Node* found = findNode(root, sub.root->value);
			return areEqualTrees(found, sub.root);
		}

		void print(std::ostream& os = std::cout) const {
			const bool useColor = (&os == &std::cout);
			if (!root) {
				os << (useColor ? "\033[33m[Дерево пусто]\033[0m\n" : "[Дерево пусто]\n");
				return;
			}
			printHelper(root->right, "", false, os, useColor);
			os << (useColor ? "\033[32m" : "") << root->value << (useColor ? "\033[0m" : "")
			   << " (h=" << root->height << ") [КОРЕНЬ]\n";
			printHelper(root->left, "", true, os, useColor);
		}
};


#endif