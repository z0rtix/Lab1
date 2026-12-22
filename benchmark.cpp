#include "benchmark.hpp"
#include "AVLTree.hpp"

#include <chrono>
#include <cstddef>
#include <iostream>
#include <random>
#include <string>
#include <utility>


struct BenchmarkRow {
	size_t elements;
	long long insertMs;
	long long removeMs;
	long long avlSearchUs;
	long long arraySearchUs;
};

static bool linearSearchInArray(const int* arr, size_t size, int target) noexcept {
	for (size_t i = 0; i < size; i++) {
		if (arr[i] == target) return true;
	}
	return false;
}

static void printPaddedText(const std::string& text, int width) {
	std::cout << "| " << text;
	int spaces = width - static_cast<int>(text.length()) - 1;
	for (int i = 0; i < spaces; i++) {
		std::cout << " ";
	}
}

static std::string formatSpeedup(long long avlUs, long long arrUs) {
	if (avlUs <= 0) {
		return "-";
	}
	long long tenths = (arrUs * 10) / avlUs;
	return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + "x";
}


void runBenchmarks() {
	std::cout << "\n\033[36m========================================================================================================\033[0m\n";
	std::cout << "\033[36m                     БЕНЧМАРК: АВЛ-ДЕРЕВО O(log N) ПРОТИВ ЛИНЕЙНОГО МАССИВА O(N)                        \033[0m\n";
	std::cout << "\033[36m========================================================================================================\033[0m\n";
	std::cout << "Выполняется замер времени на уникальных перемешанных наборах от 25 000 до 1 000 000 элементов...\n\n";

	{
		AVLTree<int> warmupTree;
		for (int i = 0; i < 20000; i++) warmupTree.insert(i);
	}

	const int stepsCount = 5;
	const size_t sizes[stepsCount] = {25000, 50000, 100000, 500000, 1000000};
	BenchmarkRow rows[stepsCount];

	for (int step = 0; step < stepsCount; step++) {
		const size_t count = sizes[step];
		int* values = new int[count];

		try {
			for (size_t i = 0; i < count; i++) {
				values[i] = static_cast<int>(i);
			}

			std::mt19937 rng(42);
			for (size_t i = count - 1; i > 0; i--) {
				std::uniform_int_distribution<size_t> dist(0, i);
				std::swap(values[i], values[dist(rng)]);
			}

			AVLTree<int> tree;

			auto startIns = std::chrono::steady_clock::now();
			for (size_t i = 0; i < count; i++) {
				tree.insert(values[i]);
			}
			auto endIns = std::chrono::steady_clock::now();
			long long insTime = std::chrono::duration_cast<std::chrono::milliseconds>(endIns - startIns).count();

			const size_t searchQueries = 3000;
			volatile size_t foundAvl = 0;
			auto startAvlSrch = std::chrono::steady_clock::now();
			for (size_t i = 0; i < searchQueries; i++) {
				size_t idx = (i * 997) % count;
				if (tree.contains(values[idx])) {
					foundAvl = foundAvl + 1;
				}
			}
			auto endAvlSrch = std::chrono::steady_clock::now();
			long long avlSrchTime = std::chrono::duration_cast<std::chrono::microseconds>(endAvlSrch - startAvlSrch).count();

			volatile size_t foundArr = 0;
			auto startArrSrch = std::chrono::steady_clock::now();
			for (size_t i = 0; i < searchQueries; i++) {
				size_t idx = (i * 997) % count;
				if (linearSearchInArray(values, count, values[idx])) {
					foundArr = foundArr + 1;
				}
			}
			auto endArrSrch = std::chrono::steady_clock::now();
			long long arrSrchTime = std::chrono::duration_cast<std::chrono::microseconds>(endArrSrch - startArrSrch).count();

			if (foundAvl != searchQueries || foundArr != searchQueries) {
				std::cerr << "\033[31mОшибка консистентности поиска на N=" << count << "\033[0m\n";
			}

			const size_t removeQueries = count / 2;
			auto startRem = std::chrono::steady_clock::now();
			for (size_t i = 0; i < removeQueries; i++) {
				tree.remove(values[i]);
			}
			auto endRem = std::chrono::steady_clock::now();
			long long remTime = std::chrono::duration_cast<std::chrono::milliseconds>(endRem - startRem).count();

			rows[step] = {count, insTime, remTime, avlSrchTime, arrSrchTime};
		} catch (...) {
			delete[] values;
			throw;
		}

		delete[] values;
	}

	std::cout << "+---------------+-----------------+-------------------+---------------------+---------------------+--------------+\n";
	std::cout << "| Элементов (N) | Вставка N (мс)  | Удаление N/2 (мс) | Поиск АВЛ 3k (мкс)  | Поиск Массив (мкс)  | Ускорение    |\n";
	std::cout << "+---------------+-----------------+-------------------+---------------------+---------------------+--------------+\n";

	for (int step = 0; step < stepsCount; step++) {
		printPaddedText(std::to_string(rows[step].elements), 15);
		printPaddedText(std::to_string(rows[step].insertMs), 17);
		printPaddedText(std::to_string(rows[step].removeMs), 19);
		printPaddedText(std::to_string(rows[step].avlSearchUs), 21);
		printPaddedText(std::to_string(rows[step].arraySearchUs), 21);
		printPaddedText(formatSpeedup(rows[step].avlSearchUs, rows[step].arraySearchUs), 14);
		std::cout << "|\n";
	}

	std::cout << "+---------------+-----------------+-------------------+---------------------+---------------------+--------------+\n\n";
}