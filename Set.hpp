#ifndef SET_HPP
#define SET_HPP

#include "AVLTree.hpp"

#include <cstddef>
#include <utility>


template <typename T>
class Set {
	private:
		AVLTree<T> tree;

	public:
		Set() noexcept : tree() {}

		Set(const Set& other) : tree(other.tree) {}

		Set(Set&& other) noexcept : tree(std::move(other.tree)) {}

		Set& operator=(const Set& other) {
			if (this != &other) {
				tree = other.tree;
			}
			return *this;
		}

		Set& operator=(Set&& other) noexcept {
			if (this != &other) {
				tree = std::move(other.tree);
			}
			return *this;
		}

		~Set() noexcept = default;

		bool insert(const T& val) {
			return tree.insert(val);
		}

		bool insert(T&& val) {
			return tree.insert(std::move(val));
		}

		bool remove(const T& val) {
			return tree.remove(val);
		}

		bool contains(const T& val) const {
			return tree.contains(val);
		}

		size_t size() const noexcept {
			return tree.size();
		}

		bool empty() const noexcept {
			return tree.empty();
		}

		void clear() noexcept {
			tree.clear();
		}

		Set unionWith(const Set& other) const {
			const Set& larger = (size() >= other.size()) ? *this : other;
			const Set& smaller = (size() >= other.size()) ? other : *this;
			Set result = larger;
			smaller.tree.traverse(TraversalOrder::LKP, [&](const T& item) {
				result.insert(item);
			});
			return result;
		}

		Set intersectWith(const Set& other) const {
			const Set& smaller = (size() <= other.size()) ? *this : other;
			const Set& larger = (size() <= other.size()) ? other : *this;
			Set result;
			smaller.tree.traverse(TraversalOrder::LKP, [&](const T& item) {
				if (larger.contains(item)) {
					result.insert(item);
				}
			});
			return result;
		}

		Set differenceWith(const Set& other) const {
			Set result;
			tree.traverse(TraversalOrder::LKP, [&](const T& item) {
				if (!other.contains(item)) {
					result.insert(item);
				}
			});
			return result;
		}

		bool isSubsetOf(const Set& other) const {
			if (size() > other.size()) return false;
			bool isSub = true;
			tree.traverse(TraversalOrder::LKP, [&](const T& item) {
				if (isSub && !other.contains(item)) {
					isSub = false;
				}
			});
			return isSub;
		}

		bool operator==(const Set& other) const {
			if (size() != other.size()) return false;
			return isSubsetOf(other);
		}

		bool operator!=(const Set& other) const {
			return !(*this == other);
		}

		template <typename Func>
		void forEach(Func callback) const {
			tree.traverse(TraversalOrder::LKP, callback);
		}

		void print(std::ostream& os = std::cout) const {
			os << "{ ";
			bool first = true;
			forEach([&](const T& item) {
				if (!first) os << ", ";
				os << item;
				first = false;
			});
			os << " }\n";
		}
};


#endif