#include "Histogram_test.h"
#include "Histogram.h"
#include "Benchmark.h"
#include <stdexcept>

void runHistogramTests() {
    DynamicArray<double> data;
    for (double x : {1, 2, 2, 3, 7, 9, 10}) data.append(x);
    Histogram histogram;
    histogram.build(data, 5, 0, 10);
    int total = 0;
    int binCount = 0;
    histogram.forEachBin([&](const HistogramRange& range, const int& count) {
        total += count;
        ++binCount;
        if (range.min == 2 && count != 3) throw std::runtime_error("Histogram range [2,4) wrong count");
    });
    if (total != 7 || binCount != 4)
        throw std::runtime_error("Histogram total or nonempty bins wrong");
    lr2bench::LinearHistogram linear;
    linear.build(data, 5, 0, 10);
    histogram.forEachBin([&](const HistogramRange& range, const int& count) {
        if (linear.countFor(range) != count) throw std::runtime_error("BST/linear histogram mismatch");
    });
    histogram.clear();
    total = 0;
    histogram.forEachBin([&](const HistogramRange&, const int& count) { total += count; });
    if (total != 0) throw std::runtime_error("Histogram clear failed");
}
