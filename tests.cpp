#include "tests.hpp"
#include "AVLTree.hpp"
#include "Set.hpp"
#include "Person.hpp"

#include <cstddef>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>


static void checkCondition(bool cond, const char* expr, int line) {
	if (!cond) {
		std::cerr << "\033[31m[FAIL] Ошибка проверки на строке " << line << ": " << expr << "\033[0m\n";
		std::exit(1);
	}
}

#define CHECK(expr) checkCondition((expr), #expr, __LINE__)


class MemoryTracker {
	private:
		int id;
		static int activeCount;
		static int failCopyAt;

	public:
		explicit MemoryTracker(int val = 0) noexcept : id(val) {
			activeCount++;
		}

		MemoryTracker(const MemoryTracker& other) : id(other.id) {
			if (failCopyAt == 0) {
				throw std::runtime_error("Simulated copy failure");
			}
			if (failCopyAt > 0) {
				failCopyAt--;
			}
			activeCount++;
		}

		MemoryTracker(MemoryTracker&& other) noexcept : id(other.id) {
			other.id = -1;
			activeCount++;
		}

		MemoryTracker& operator=(const MemoryTracker& other) noexcept {
			if (this != &other) {
				id = other.id;
			}
			return *this;
		}

		MemoryTracker& operator=(MemoryTracker&& other) noexcept {
			if (this != &other) {
				id = other.id;
				other.id = -1;
			}
			return *this;
		}

		~MemoryTracker() noexcept {
			activeCount--;
		}

		bool operator<(const MemoryTracker& other) const noexcept {
			return id < other.id;
		}

		static int getActiveCount() noexcept {
			return activeCount;
		}

		static void setFailCopyAt(int count) noexcept {
			failCopyAt = count;
		}
};

int MemoryTracker::activeCount = 0;
int MemoryTracker::failCopyAt = -1;

static void testEmptyAndDuplicates() {
	AVLTree<int> tree;
	CHECK(tree.empty() == true);
	CHECK(tree.size() == 0);
	CHECK(tree.height() == 0);
	CHECK(tree.contains(10) == false);
	CHECK(tree.remove(10) == false);

	int visited = 0;
	tree.traverse(TraversalOrder::LKP, [&](int) { visited++; });
	CHECK(visited == 0);

	AVLTree<int> emptyFiltered = tree.where([](int x) { return x > 0; });
	CHECK(emptyFiltered.empty() == true);

	CHECK(tree.insert(10) == true);
	CHECK(tree.empty() == false);
	CHECK(tree.size() == 1);
	CHECK(tree.height() == 1);
	CHECK(tree.contains(10) == true);

	CHECK(tree.remove(10) == true);
	CHECK(tree.empty() == true);
	CHECK(tree.size() == 0);
	CHECK(tree.height() == 0);

	CHECK(tree.insert(10) == true);
	CHECK(tree.insert(10) == false);
	CHECK(tree.size() == 1);

	int rvalDup = 10;
	CHECK(tree.insert(std::move(rvalDup)) == false);
	CHECK(tree.size() == 1);

	int rvalNew = 20;
	CHECK(tree.insert(std::move(rvalNew)) == true);
	CHECK(tree.size() == 2);

	tree.clear();
	CHECK(tree.empty() == true);
	CHECK(tree.size() == 0);

	std::cout << "\033[32m[OK]\033[0m Тест 01: Граничные случаи пустого дерева, rvalue-вставка и дубликаты\n";
}

static void testAllRotations() {
	AVLTree<int> treeRR;
	treeRR.insert(10);
	treeRR.insert(20);
	treeRR.insert(30);
	int resRR[3];
	int idx = 0;
	treeRR.traverse(TraversalOrder::KLP, [&](int x) { resRR[idx++] = x; });
	CHECK(resRR[0] == 20 && resRR[1] == 10 && resRR[2] == 30);

	AVLTree<int> treeLL;
	treeLL.insert(30);
	treeLL.insert(20);
	treeLL.insert(10);
	int resLL[3];
	idx = 0;
	treeLL.traverse(TraversalOrder::KLP, [&](int x) { resLL[idx++] = x; });
	CHECK(resLL[0] == 20 && resLL[1] == 10 && resLL[2] == 30);

	AVLTree<int> treeLR;
	treeLR.insert(30);
	treeLR.insert(10);
	treeLR.insert(20);
	int resLR[3];
	idx = 0;
	treeLR.traverse(TraversalOrder::KLP, [&](int x) { resLR[idx++] = x; });
	CHECK(resLR[0] == 20 && resLR[1] == 10 && resLR[2] == 30);

	AVLTree<int> treeRL;
	treeRL.insert(10);
	treeRL.insert(30);
	treeRL.insert(20);
	int resRL[3];
	idx = 0;
	treeRL.traverse(TraversalOrder::KLP, [&](int x) { resRL[idx++] = x; });
	CHECK(resRL[0] == 20 && resRL[1] == 10 && resRL[2] == 30);

	AVLTree<int> remRR;
	remRR.insert(20);
	remRR.insert(10);
	remRR.insert(30);
	remRR.insert(40);
	CHECK(remRR.remove(10) == true);
	int resRemRR[3];
	idx = 0;
	remRR.traverse(TraversalOrder::KLP, [&](int x) { resRemRR[idx++] = x; });
	CHECK(resRemRR[0] == 30 && resRemRR[1] == 20 && resRemRR[2] == 40);

	AVLTree<int> remRL;
	remRL.insert(20);
	remRL.insert(10);
	remRL.insert(40);
	remRL.insert(30);
	CHECK(remRL.remove(10) == true);
	int resRemRL[3];
	idx = 0;
	remRL.traverse(TraversalOrder::KLP, [&](int x) { resRemRL[idx++] = x; });
	CHECK(resRemRL[0] == 30 && resRemRL[1] == 20 && resRemRL[2] == 40);

	AVLTree<int> remLL;
	remLL.insert(30);
	remLL.insert(40);
	remLL.insert(20);
	remLL.insert(10);
	CHECK(remLL.remove(40) == true);
	int resRemLL[3];
	idx = 0;
	remLL.traverse(TraversalOrder::KLP, [&](int x) { resRemLL[idx++] = x; });
	CHECK(resRemLL[0] == 20 && resRemLL[1] == 10 && resRemLL[2] == 30);

	AVLTree<int> remLR;
	remLR.insert(30);
	remLR.insert(40);
	remLR.insert(10);
	remLR.insert(20);
	CHECK(remLR.remove(40) == true);
	int resRemLR[3];
	idx = 0;
	remLR.traverse(TraversalOrder::KLP, [&](int x) { resRemLR[idx++] = x; });
	CHECK(resRemLR[0] == 20 && resRemLR[1] == 10 && resRemLR[2] == 30);

	std::cout << "\033[32m[OK]\033[0m Тест 02: Все 4 вида балансировки АВЛ (вставка и удаление)\n";
}

static void testRemoveAllCases() {
	AVLTree<int> tree;
	int values[] = {50, 25, 75, 10, 30, 60, 90, 5, 65};
	for (int i = 0; i < 9; i++) {
		tree.insert(values[i]);
	}
	CHECK(tree.size() == 9);

	CHECK(tree.remove(5) == true);
	CHECK(tree.contains(5) == false);
	CHECK(tree.size() == 8);

	CHECK(tree.remove(60) == true);
	CHECK(tree.contains(60) == false);
	CHECK(tree.contains(65) == true);
	CHECK(tree.size() == 7);

	CHECK(tree.remove(25) == true);
	CHECK(tree.contains(25) == false);
	CHECK(tree.contains(10) == true);
	CHECK(tree.contains(30) == true);
	CHECK(tree.size() == 6);

	CHECK(tree.remove(50) == true);
	CHECK(tree.contains(50) == false);
	CHECK(tree.size() == 5);

	CHECK(tree.remove(999) == false);
	CHECK(tree.size() == 5);

	AVLTree<int> minWithRight;
	int items[] = {20, 10, 40, 5, 30, 50, 35};
	for (int i = 0; i < 7; i++) {
		minWithRight.insert(items[i]);
	}
	CHECK(minWithRight.remove(20) == true);
	CHECK(minWithRight.size() == 6);
	CHECK(minWithRight.contains(20) == false);

	int expected[] = {5, 10, 30, 35, 40, 50};
	int idx = 0;
	minWithRight.traverse(TraversalOrder::LKP, [&](int x) {
		CHECK(x == expected[idx++]);
	});
	CHECK(idx == 6);

	std::cout << "\033[32m[OK]\033[0m Тест 03: Удаление (лист, 1 и 2 потомка, корень, правый ребенок у minNode)\n";
}

static void testAllSixTraversals() {
	AVLTree<int> tree;
	int items[] = {40, 20, 60, 10, 30, 50, 70};
	for (int i = 0; i < 7; i++) {
		tree.insert(items[i]);
	}

	int buf[7];
	int idx = 0;

	int expKLP[] = {40, 20, 10, 30, 60, 50, 70};
	idx = 0;
	tree.traverse(TraversalOrder::KLP, [&](int x) { buf[idx++] = x; });
	for (int i = 0; i < 7; i++) CHECK(buf[i] == expKLP[i]);

	int expKPL[] = {40, 60, 70, 50, 20, 30, 10};
	idx = 0;
	tree.traverse(TraversalOrder::KPL, [&](int x) { buf[idx++] = x; });
	for (int i = 0; i < 7; i++) CHECK(buf[i] == expKPL[i]);

	int expLKP[] = {10, 20, 30, 40, 50, 60, 70};
	idx = 0;
	tree.traverse(TraversalOrder::LKP, [&](int x) { buf[idx++] = x; });
	for (int i = 0; i < 7; i++) CHECK(buf[i] == expLKP[i]);

	int expLPK[] = {10, 30, 20, 50, 70, 60, 40};
	idx = 0;
	tree.traverse(TraversalOrder::LPK, [&](int x) { buf[idx++] = x; });
	for (int i = 0; i < 7; i++) CHECK(buf[i] == expLPK[i]);

	int expPLK[] = {70, 50, 60, 30, 10, 20, 40};
	idx = 0;
	tree.traverse(TraversalOrder::PLK, [&](int x) { buf[idx++] = x; });
	for (int i = 0; i < 7; i++) CHECK(buf[i] == expPLK[i]);

	int expPKL[] = {70, 60, 50, 40, 30, 20, 10};
	idx = 0;
	tree.traverse(TraversalOrder::PKL, [&](int x) { buf[idx++] = x; });
	for (int i = 0; i < 7; i++) CHECK(buf[i] == expPKL[i]);

	std::cout << "\033[32m[OK]\033[0m Тест 04: Точная проверка всех 6 обходов (КЛП, КПЛ, ЛКП, ЛПК, ПЛК, ПКЛ)\n";
}

static void testFunctionalMethods() {
	AVLTree<int> tree;
	for (int i = 1; i <= 5; i++) {
		tree.insert(i);
	}

	AVLTree<int> mapped = tree.map([](int x) { return x * 10; });
	CHECK(mapped.size() == 5);
	CHECK(mapped.contains(10) == true);
	CHECK(mapped.contains(50) == true);
	CHECK(mapped.contains(1) == false);

	AVLTree<int> collapsed = tree.map([](int x) { return x % 2; });
	CHECK(collapsed.size() == 2);
	CHECK(collapsed.contains(0) == true);
	CHECK(collapsed.contains(1) == true);

	AVLTree<int> filtered = tree.where([](int x) { return x % 2 == 0; });
	CHECK(filtered.size() == 2);
	CHECK(filtered.contains(2) == true);
	CHECK(filtered.contains(4) == true);
	CHECK(filtered.contains(3) == false);

	AVLTree<int> noneMatched = tree.where([](int x) { return x > 100; });
	CHECK(noneMatched.empty() == true);

	int sum = tree.reduce([](int val, int acc) { return val + acc; }, 0);
	CHECK(sum == 15);

	int product = tree.reduce([](int val, int acc) { return val * acc; }, 1);
	CHECK(product == 120);

	int ordered = tree.reduce([](int val, int acc) { return acc * 10 + val; }, 0);
	CHECK(ordered == 12345);

	std::cout << "\033[32m[OK]\033[0m Тест 05: Функциональные операции map, where, reduce\n";
}

static void testSubtreesAndEquality() {
	AVLTree<int> tree;
	tree.insert(40);
	tree.insert(20);
	tree.insert(60);
	tree.insert(10);
	tree.insert(30);

	AVLTree<int> sub = tree.extractSubtree(20);
	CHECK(sub.size() == 3);
	CHECK(sub.contains(20) == true);
	CHECK(sub.contains(10) == true);
	CHECK(sub.contains(30) == true);
	CHECK(tree.containsSubtree(sub) == true);

	AVLTree<int> subCopy = sub;
	CHECK(sub == subCopy);
	subCopy.insert(99);
	CHECK(sub != subCopy);
	CHECK(tree.containsSubtree(subCopy) == false);

	AVLTree<int> fakeSub;
	fakeSub.insert(20);
	fakeSub.insert(10);
	fakeSub.insert(35);
	CHECK(tree.containsSubtree(fakeSub) == false);

	AVLTree<int> shapeA;
	shapeA.insert(2);
	shapeA.insert(1);
	shapeA.insert(3);
	shapeA.insert(4);

	AVLTree<int> shapeB;
	shapeB.insert(3);
	shapeB.insert(2);
	shapeB.insert(4);
	shapeB.insert(1);
	CHECK(shapeA != shapeB);

	AVLTree<int> emptySub;
	CHECK(tree.containsSubtree(emptySub) == true);
	CHECK(emptySub.containsSubtree(sub) == false);

	sub.insert(999);
	CHECK(tree.contains(999) == false);

	std::cout << "\033[32m[OK]\033[0m Тест 06: Извлечение поддерева, поиск поддерева и операторы == / !=\n";
}

static void testRuleOfFiveAndSelfAssignment() {
	static_assert(std::is_nothrow_move_constructible_v<AVLTree<int>>, "AVLTree move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<AVLTree<int>>, "AVLTree move assign must be noexcept");
	static_assert(std::is_nothrow_move_constructible_v<Set<int>>, "Set move ctor must be noexcept");
	static_assert(std::is_nothrow_move_assignable_v<Set<int>>, "Set move assign must be noexcept");
	static_assert(!std::is_convertible_v<int, PersonID>, "PersonID ctor must be explicit");

	AVLTree<int> t1;
	t1.insert(10);
	t1.insert(20);
	t1.insert(30);

	AVLTree<int> t2(t1);
	CHECK(t2 == t1);
	t2.insert(40);
	CHECK(t2 != t1);
	CHECK(t1.size() == 3);

	AVLTree<int> t3;
	t3.insert(99);
	t3 = t1;
	CHECK(t3 == t1);
	CHECK(t3.contains(99) == false);

	AVLTree<int>& selfRef = t3;
	t3 = selfRef;
	CHECK(t3.size() == 3);
	CHECK(t3.contains(20) == true);

	AVLTree<int> t4(std::move(t1));
	CHECK(t4.size() == 3);
	CHECK(t1.empty() == true);
	CHECK(t1.size() == 0);
	CHECK(t1.insert(55) == true);
	CHECK(t1.contains(55) == true);
	CHECK(t1.remove(55) == true);

	AVLTree<int> t5;
	t5.insert(1);
	t5 = std::move(t4);
	CHECK(t5.size() == 3);
	CHECK(t4.empty() == true);

	AVLTree<int>& selfMoveRef = t5;
	t5 = std::move(selfMoveRef);
	CHECK(t5.size() == 3);
	CHECK(t5.contains(10) == true);

	std::cout << "\033[32m[OK]\033[0m Тест 07: Правило пяти (копирование, перемещение, самоприсваивание, контракты)\n";
}

static void testExceptions() {
	AVLTree<int> emptyTree;

	AVLTree<int> mappedEmpty = emptyTree.map([](int x) { return x * 2; });
	CHECK(mappedEmpty.empty() == true);

	bool reduceThrown = false;
	try {
		emptyTree.reduce([](int x, int acc) { return x + acc; }, 0);
	} catch (const std::runtime_error&) {
		reduceThrown = true;
	}
	CHECK(reduceThrown == true);

	bool extractEmptyThrown = false;
	try {
		emptyTree.extractSubtree(42);
	} catch (const std::invalid_argument&) {
		extractEmptyThrown = true;
	}
	CHECK(extractEmptyThrown == true);

	emptyTree.insert(10);
	bool extractMissingThrown = false;
	try {
		emptyTree.extractSubtree(999);
	} catch (const std::invalid_argument&) {
		extractMissingThrown = true;
	}
	CHECK(extractMissingThrown == true);

	std::cout << "\033[32m[OK]\033[0m Тест 08: Перехват исключений (runtime_error, invalid_argument)\n";
}

static void testSetOperationsAndRuleOfFive() {
	Set<int> a;
	Set<int> b;
	Set<int> emptySet;

	for (int i = 1; i <= 5; i++) a.insert(i);
	for (int i = 4; i <= 8; i++) b.insert(i);

	Set<int> un = a.unionWith(b);
	CHECK(un.size() == 8);

	Set<int> inter = a.intersectWith(b);
	CHECK(inter.size() == 2);
	CHECK(inter.contains(4) == true);
	CHECK(inter.contains(5) == true);

	Set<int> diff = a.differenceWith(b);
	CHECK(diff.size() == 3);
	CHECK(diff.contains(1) == true);
	CHECK(diff.contains(3) == true);
	CHECK(diff.contains(4) == false);

	CHECK(a.unionWith(emptySet) == a);
	CHECK(emptySet.unionWith(a) == a);
	CHECK(a.intersectWith(emptySet).empty() == true);
	CHECK(emptySet.isSubsetOf(a) == true);

	CHECK(inter.isSubsetOf(a) == true);
	CHECK(a.isSubsetOf(un) == true);
	CHECK(un.isSubsetOf(a) == false);

	Set<int> sameOrderA;
	sameOrderA.insert(2);
	sameOrderA.insert(1);
	sameOrderA.insert(3);
	sameOrderA.insert(4);

	Set<int> sameOrderB;
	sameOrderB.insert(3);
	sameOrderB.insert(2);
	sameOrderB.insert(4);
	sameOrderB.insert(1);
	CHECK(sameOrderA == sameOrderB);

	std::ostringstream oss;
	inter.print(oss);
	CHECK(oss.str() == "{ 4, 5 }\n");

	Set<int> copyA(a);
	CHECK(copyA == a);
	copyA.remove(1);
	CHECK(copyA != a);

	Set<int> assigned;
	assigned.insert(99);
	assigned = a;
	CHECK(assigned == a);
	Set<int>& selfCopyRef = assigned;
	assigned = selfCopyRef;
	CHECK(assigned == a);

	Set<int> movedA(std::move(copyA));
	CHECK(movedA.size() == 4);
	CHECK(copyA.empty() == true);
	CHECK(copyA.insert(77) == true);
	CHECK(copyA.contains(77) == true);

	Set<int> moveAssigned;
	moveAssigned = std::move(movedA);
	CHECK(moveAssigned.size() == 4);
	CHECK(movedA.empty() == true);
	Set<int>& selfMoveRef = moveAssigned;
	moveAssigned = std::move(selfMoveRef);
	CHECK(moveAssigned.size() == 4);

	int rvalSetItem = 100;
	CHECK(moveAssigned.insert(std::move(rvalSetItem)) == true);
	CHECK(moveAssigned.contains(100) == true);

	std::cout << "\033[32m[OK]\033[0m Тест 09: Множество Set (операции, пустые, порядок, вывод, Rule of 5)\n";
}

static void testStudentsAndTeachers() {
	AVLTree<Student> students;
	Student s1(PersonID(10, 1), "Artem", "Tokovenko", 4.9);
	Student s2(PersonID(10, 2), "Petr", "Petrov", 3.5);
	Student s3(PersonID(9, 99), "Anna", "Sidorova", 5.0);
	Student s1Dup(PersonID(10, 1), "Clone", "User", 2.0);

	CHECK(students.insert(s1) == true);
	CHECK(students.insert(s2) == true);
	CHECK(students.insert(s3) == true);
	CHECK(students.insert(s1Dup) == false);
	CHECK(students.size() == 3);
	CHECK(students.contains(s1) == true);

	AVLTree<Student> best = students.where([](const Student& s) {
		return s.getGPA() >= 4.5;
	});
	CHECK(best.size() == 2);

	AVLTree<Teacher> teachers;
	Teacher t1(PersonID(50, 1), "Igor", "Sedykh", "Software Engineering");
	Teacher t2(PersonID(50, 2), "Roman", "Dushkin", "Cybernetics");
	CHECK(teachers.insert(t1) == true);
	CHECK(teachers.insert(t2) == true);
	CHECK(teachers.contains(t1) == true);
	CHECK(teachers.remove(t1) == true);
	CHECK(teachers.size() == 1);

	AVLTree<PersonID> idTree;
	CHECK(idTree.insert(PersonID(10, 2)) == true);
	CHECK(idTree.insert(PersonID(10, 1)) == true);
	CHECK(idTree.insert(PersonID(10, 2)) == false);
	CHECK(idTree.size() == 2);

	Set<PersonID> idSet;
	CHECK(idSet.insert(PersonID(10, 2)) == true);
	CHECK(idSet.insert(PersonID(10, 1)) == true);
	CHECK(idSet.insert(PersonID(10, 2)) == false);
	CHECK(idSet.contains(PersonID(10, 1)) == true);
	CHECK(idSet.size() == 2);

	std::ostringstream idOut;
	idSet.print(idOut);
	CHECK(idOut.str() == "{ [10-1], [10-2] }\n");

	std::cout << "\033[32m[OK]\033[0m Тест 10: Работа дерева и множества с Student, Teacher и PersonID\n";
}

static void testStressSequentialInsert() {
	AVLTree<int> tree;
	const int count = 1000;
	for (int i = 1; i <= count; i++) {
		CHECK(tree.insert(i) == true);
	}
	CHECK(tree.size() == static_cast<size_t>(count));
	CHECK(tree.height() <= 14);

	int prev = 0;
	tree.traverse(TraversalOrder::LKP, [&](int val) {
		CHECK(val > prev);
		prev = val;
	});

	for (int i = 1; i <= count; i += 2) {
		CHECK(tree.remove(i) == true);
	}
	CHECK(tree.size() == static_cast<size_t>(count / 2));
	CHECK(tree.height() <= 12);

	prev = 0;
	tree.traverse(TraversalOrder::LKP, [&](int val) {
		CHECK(val > prev && val % 2 == 0);
		prev = val;
	});

	for (int i = 2; i <= count; i += 2) {
		CHECK(tree.remove(i) == true);
	}
	CHECK(tree.empty() == true);
	CHECK(tree.height() == 0);

	for (int i = count; i >= 1; i--) {
		CHECK(tree.insert(i) == true);
	}
	CHECK(tree.size() == static_cast<size_t>(count));
	CHECK(tree.height() <= 14);

	prev = 0;
	tree.traverse(TraversalOrder::LKP, [&](int val) {
		CHECK(val > prev);
		prev = val;
	});

	std::cout << "\033[32m[OK]\033[0m Тест 11: Стресс-тест (прямой/обратный порядок, контроль высоты, полное удаление)\n";
}

static void testMemoryLeaksWithTracker() {
	CHECK(MemoryTracker::getActiveCount() == 0);
	{
		AVLTree<MemoryTracker> tree;
		for (int i = 0; i < 500; i++) {
			tree.insert(MemoryTracker(i));
		}
		CHECK(tree.size() == 500);
		CHECK(MemoryTracker::getActiveCount() == 500);

		AVLTree<MemoryTracker> copy = tree;
		CHECK(MemoryTracker::getActiveCount() == 1000);

		AVLTree<MemoryTracker> moved = std::move(tree);
		CHECK(MemoryTracker::getActiveCount() == 1000);
		CHECK(tree.empty() == true);

		for (int i = 0; i < 250; i++) {
			copy.remove(MemoryTracker(i));
		}
		CHECK(copy.size() == 250);
		CHECK(MemoryTracker::getActiveCount() == 750);

		copy.clear();
		CHECK(MemoryTracker::getActiveCount() == 500);

		AVLTree<MemoryTracker> dst;
		dst.insert(MemoryTracker(1000));
		dst.insert(MemoryTracker(1001));
		CHECK(MemoryTracker::getActiveCount() == 502);

		bool copyFailed = false;
		MemoryTracker::setFailCopyAt(10);
		try {
			dst = moved;
		} catch (const std::runtime_error&) {
			copyFailed = true;
		}
		MemoryTracker::setFailCopyAt(-1);

		CHECK(copyFailed == true);
		CHECK(dst.size() == 2);
		CHECK(dst.contains(MemoryTracker(1000)) == true);
		CHECK(dst.contains(MemoryTracker(1001)) == true);
		CHECK(MemoryTracker::getActiveCount() == 502);

		{
			Set<MemoryTracker> trackedA;
			Set<MemoryTracker> trackedB;
			trackedA.insert(MemoryTracker(1));
			trackedA.insert(MemoryTracker(2));
			trackedB.insert(MemoryTracker(2));
			trackedB.insert(MemoryTracker(3));

			Set<MemoryTracker> trackedUnion = trackedA.unionWith(trackedB);
			Set<MemoryTracker> trackedInter = trackedA.intersectWith(trackedB);
			Set<MemoryTracker> trackedDiff = trackedA.differenceWith(trackedB);

			CHECK(trackedUnion.size() == 3);
			CHECK(trackedInter.size() == 1);
			CHECK(trackedDiff.size() == 1);
			CHECK(trackedA.isSubsetOf(trackedUnion) == true);
			CHECK(trackedUnion != trackedA);
		}
		CHECK(MemoryTracker::getActiveCount() == 502);
	}
	CHECK(MemoryTracker::getActiveCount() == 0);

	std::cout << "\033[32m[OK]\033[0m Тест 12: Контроль памяти MemoryTracker (AVLTree и Set, 0 утечек)\n";
}


void runAllTests() {
	std::cout << "\n\033[36m======================================================================\033[0m\n";
	std::cout << "\033[36m                  ЗАПУСК МОДУЛЬНЫХ ТЕСТОВ (12 БЛОКОВ)                 \033[0m\n";
	std::cout << "\033[36m======================================================================\033[0m\n";

	testEmptyAndDuplicates();
	testAllRotations();
	testRemoveAllCases();
	testAllSixTraversals();
	testFunctionalMethods();
	testSubtreesAndEquality();
	testRuleOfFiveAndSelfAssignment();
	testExceptions();
	testSetOperationsAndRuleOfFive();
	testStudentsAndTeachers();
	testStressSequentialInsert();
	testMemoryLeaksWithTracker();

	std::cout << "\033[36m----------------------------------------------------------------------\033[0m\n";
	std::cout << "\033[32m[OK] Все 12 блоков тестирования пройдены!\033[0m\n\n";
}