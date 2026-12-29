#ifndef LR2_BENCHMARK_H
#define LR2_BENCHMARK_H

#include "AVLTree.h"
#include "AlphaPtr.h"
#include "BinaryTree.h"
#include "DynamicArray.h"
#include "Histogram.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

namespace lr2bench {

struct Results {
    std::string report;
    std::string csv;
};

inline std::string csvHeader() {
    return "mode,order,algorithm,n,bins,build_ms,search_ms\n";
}

struct Row {
    std::string mode, order, algorithm;
    int n = 0, bins = 0;
    double buildMs = 0, searchMs = 0;
};

inline void addRow(Results& result, const Row& row) {
    std::ostringstream out;
    out << std::fixed << std::setprecision(6)
        << row.mode << ',' << row.order << ',' << row.algorithm << ','
        << row.n << ',' << row.bins << ',' << row.buildMs << ',' << row.searchMs << '\n';
    result.csv += out.str();

    out.str("");
    out.clear();
    out << std::fixed << std::setprecision(6)
        << std::left << std::setw(13) << row.order
        << std::setw(19) << row.algorithm
        << std::right << std::setw(12) << row.buildMs
        << std::setw(14) << row.searchMs << '\n';
    result.report += out.str();
}

inline void validate(int n, int repeats) {
    if (n <= 0 || n > 5000 || repeats <= 0 || repeats > 5)
        throw std::invalid_argument("N должно быть 1..5000, повторов 1..5");
}

inline DynamicArray<int> makeKeys(int n, int variant) {
    DynamicArray<int> keys;
    for (int i = 0; i < n; ++i) keys.append(i);
    if (variant == 1) std::reverse(keys.begin(), keys.end());
    if (variant == 2) {
        std::mt19937 rng(2026);
        std::shuffle(keys.begin(), keys.end(), rng);
    }
    return keys;
}

inline const char* orderName(int index) {
    return index == 0 ? "ascending" : (index == 1 ? "descending" : "random");
}

template<class T>
inline double ms(T start, T stop) {
    return std::chrono::duration<double, std::milli>(stop - start).count();
}

inline Results treeBenchmark(int n = 1000, int repeats = 3) {
    validate(n, repeats);
    Results r;
    r.csv = csvHeader();
    r.report = "BST vs AVL: построение и поиск по ключу (мс, среднее)\n"
               "Порядок      Алгоритм            Построение         Поиск\n";
    using Clock = std::chrono::steady_clock;
    for (int mode = 0; mode < 3; ++mode) {
        auto keys = makeKeys(n, mode);
        for (int algorithm = 0; algorithm < 2; ++algorithm) {
            double build = 0, lookup = 0;
            for (int rep = 0; rep < repeats; ++rep) {
                if (algorithm == 0) {
                    BinaryTree<int, int> tree;
                    auto start = Clock::now();
                    for (int k : keys) tree.insert(k, k * 2);
                    auto mid = Clock::now();
                    for (int k : keys) {
                        if (tree.get(k) != k * 2) throw std::runtime_error("BST lookup mismatch");
                    }
                    auto stop = Clock::now();
                    if (tree.size() != static_cast<std::size_t>(n)) throw std::runtime_error("BST size mismatch");
                    build += ms(start, mid);
                    lookup += ms(mid, stop);
                } else {
                    AVLTree<int, int> tree;
                    auto start = Clock::now();
                    for (int k : keys) tree.insert(k, k * 2);
                    auto mid = Clock::now();
                    for (int k : keys) {
                        if (tree.get(k) != k * 2) throw std::runtime_error("AVL lookup mismatch");
                    }
                    auto stop = Clock::now();
                    if (tree.size() != static_cast<std::size_t>(n)) throw std::runtime_error("AVL size mismatch");
                    build += ms(start, mid);
                    lookup += ms(mid, stop);
                }
            }
            addRow(r, {"tree", orderName(mode), algorithm == 0 ? "BST" : "AVL", n, 0,
                       build / repeats, lookup / repeats});
        }
    }
    return r;
}

inline std::string wordKey(int n) {
    std::ostringstream out;
    out << "word" << std::setw(7) << std::setfill('0') << n;
    return out.str();
}

inline std::string makeText(const DynamicArray<int>& keys) {
    std::ostringstream out;
    bool first = true;
    for (int k : keys) {
        if (!first) out << ' ';
        first = false;
        out << wordKey(k);
    }
    return out.str();
}

inline Results indexBenchmark(int n = 1000, int repeats = 3, int pageSize = 100) {
    validate(n, repeats);
    if (pageSize < 12) throw std::invalid_argument("Размер страницы для бенчмарка >= 12");
    Results r;
    r.csv = csvHeader();
    r.report = "Указатель: BST vs AVL; полный build() и поиск слов (мс, среднее)\n"
               "Порядок      Алгоритм            Построение         Поиск\n";
    using Clock = std::chrono::steady_clock;
    for (int mode = 0; mode < 3; ++mode) {
        const auto keys = makeKeys(n, mode);
        const std::string text = makeText(keys);
        for (int algorithm = 0; algorithm < 2; ++algorithm) {
            double build = 0, lookup = 0;
            for (int rep = 0; rep < repeats; ++rep) {
                if (algorithm == 0) {
                    BSTAlphabeticalIndex index;
                    auto start = Clock::now();
                    index.build(text, static_cast<std::size_t>(pageSize));
                    auto mid = Clock::now();
                    for (int k : keys)
                        if (!index.contains(wordKey(k))) throw std::runtime_error("BST index missing word");
                    auto stop = Clock::now();
                    if (index.uniqueWords() != static_cast<std::size_t>(n))
                        throw std::runtime_error("BST index wrong unique count");
                    build += ms(start, mid);
                    lookup += ms(mid, stop);
                } else {
                    AlphabeticalIndex index;
                    auto start = Clock::now();
                    index.build(text, static_cast<std::size_t>(pageSize));
                    auto mid = Clock::now();
                    for (int k : keys)
                        if (!index.contains(wordKey(k))) throw std::runtime_error("AVL index missing word");
                    auto stop = Clock::now();
                    if (index.uniqueWords() != static_cast<std::size_t>(n))
                        throw std::runtime_error("AVL index wrong unique count");
                    build += ms(start, mid);
                    lookup += ms(mid, stop);
                }
            }
            addRow(r, {"index", orderName(mode), algorithm == 0 ? "BST" : "AVL", n, 0,
                       build / repeats, lookup / repeats});
        }
    }
    return r;
}

struct BinCount {
    HistogramRange range;
    int count = 0;
    bool operator==(const BinCount& other) const {
        return histogramRangeComparator(range, other.range) == 0 && count == other.count;
    }
};


class LinearHistogram {
public:
    void build(const DynamicArray<double>& values, int bins, double minVal, double maxVal) {
        data_.clear();
        if (bins <= 0 || !(minVal < maxVal)) throw std::invalid_argument("invalid histogram parameters");
        const double width = (maxVal - minVal) / bins;
        for (double v : values) {
            if (v < minVal || v > maxVal) continue;
            int idx = static_cast<int>((v - minVal) / width);
            if (idx == bins) idx = bins - 1;
            const double lo = minVal + idx * width;
            const double hi = (idx == bins - 1) ? maxVal : lo + width;
            bool found = false;
            for (std::size_t i = 0; i < data_.getSize(); ++i) {
                if (histogramRangeComparator(data_[i].range, {lo, hi}) == 0) {
                    ++data_[i].count;
                    found = true;
                    break;
                }
            }
            if (!found) data_.append({{lo, hi}, 1});
        }
    }
    std::size_t size() const { return data_.getSize(); }
    int countFor(const HistogramRange& r) const {
        for (const auto& bin : data_)
            if (histogramRangeComparator(bin.range, r) == 0) return bin.count;
        return 0;
    }
private:
    DynamicArray<BinCount> data_;
};

inline Results histogramBenchmark(int n = 4000, int bins = 80, int repeats = 3) {
    validate(n, repeats);
    if (bins <= 0 || bins > 1000)
        throw std::invalid_argument("bins должно быть 1..1000");

    Results r;
    r.csv = csvHeader();
    r.report = "Гистограмма: BST vs линейный поиск по интервалам (мс, среднее)\n"
               "Порядок      Алгоритм            Построение         Поиск\n";
    using Clock = std::chrono::steady_clock;

    for (int mode = 0; mode < 3; ++mode) {
        const auto keys = makeKeys(n, mode);
        DynamicArray<double> data;
        for (int k : keys)
            data.append(1000.0 * (static_cast<double>(k) + 0.5) / static_cast<double>(n));

        const double minVal = 0.0;
        const double maxVal = 1000.0;
        const double width = (maxVal - minVal) / bins;
        DynamicArray<BinCount> queries;
        DynamicArray<int> queryBinIndices;
        DynamicArray<int> expectedCounts;
        for (int i = 0; i < bins; ++i)
            expectedCounts.append(0);

        for (double value : data) {
            int idx = static_cast<int>((value - minVal) / width);
            if (idx == bins) idx = bins - 1;
            const double lo = minVal + idx * width;
            const double hi = (idx == bins - 1) ? maxVal : lo + width;
            queries.append({{lo, hi}, 0});
            queryBinIndices.append(idx);
            ++expectedCounts[idx];
        }

        // Контрольная сумма нужна для проверки результатов поиска и для того,
        // чтобы компилятор не удалил поисковые операции как неиспользуемые.
        std::uint64_t expectedSum = 0;
        for (int idx : queryBinIndices)
            expectedSum += static_cast<std::uint64_t>(expectedCounts[idx]);

        for (int algorithm = 0; algorithm < 2; ++algorithm) {
            double build = 0.0;
            double lookup = 0.0;

            for (int rep = 0; rep < repeats; ++rep) {
                if (algorithm == 0) {
                    Histogram histogram;
                    const auto start = Clock::now();
                    histogram.build(data, bins, minVal, maxVal);
                    const auto built = Clock::now();
                    build += ms(start, built);


                    std::uint64_t checksum = 0;
                    const auto searchStart = Clock::now();
                    for (const BinCount& query : queries)
                        checksum += static_cast<std::uint64_t>(histogram.countFor(query.range));
                    const auto searchEnd = Clock::now();
                    lookup += ms(searchStart, searchEnd);

                    if (checksum != expectedSum)
                        throw std::runtime_error("BST histogram search mismatch");
                    int total = 0;
                    histogram.forEachBin([&](const HistogramRange&, const int& count) {
                        total += count;
                    });
                    if (total != n)
                        throw std::runtime_error("BST histogram wrong total");
                } else {
                    LinearHistogram histogram;
                    const auto start = Clock::now();
                    histogram.build(data, bins, minVal, maxVal);
                    const auto built = Clock::now();
                    build += ms(start, built);


                    std::uint64_t checksum = 0;
                    const auto searchStart = Clock::now();
                    for (const BinCount& query : queries)
                        checksum += static_cast<std::uint64_t>(histogram.countFor(query.range));
                    const auto searchEnd = Clock::now();
                    lookup += ms(searchStart, searchEnd);

                    if (checksum != expectedSum)
                        throw std::runtime_error("Linear histogram search mismatch");


                    Histogram reference;
                    reference.build(data, bins, minVal, maxVal);
                    reference.forEachBin([&](const HistogramRange& range, const int& count) {
                        if (histogram.countFor(range) != count)
                            throw std::runtime_error("Linear histogram count mismatch");
                    });
                }
            }
            addRow(r, {"histogram", orderName(mode), algorithm == 0 ? "BST" : "Linear",
                       n, bins, build / repeats, lookup / repeats});
        }
    }
    return r;
}

}

#endif // LR2_BENCHMARK_H
