#ifndef HISTOGRAM_H
#define HISTOGRAM_H

#include "BinaryTree.h"
#include "DynamicArray.h"
#include <algorithm>
#include <cmath>
#include <stdexcept>

struct HistogramRange {
    double min;
    double max;
};

inline int histogramRangeComparator(const HistogramRange& a, const HistogramRange& b) {
    if (a.min < b.min) return -1;
    if (b.min < a.min) return 1;
    if (a.max < b.max) return -1;
    if (b.max < a.max) return 1;
    return 0;
}

class Histogram {
public:
    Histogram() : data_(&histogramRangeComparator) {}
    template<typename Container>
    void build(const Container& values, int bins,
               double minVal, double maxVal) {
        data_.clear();
        if (bins <= 0) throw std::invalid_argument("bins must be positive");
        if (values.isEmpty()) return;
        if (minVal > maxVal) std::swap(minVal, maxVal);

        if (minVal == maxVal) {
            data_.insert(HistogramRange{minVal, maxVal},
                         static_cast<int>(values.getSize()));
            return;
        }

        const double width = (maxVal - minVal) / bins;
        for (double v : values) {
            if (v < minVal || v > maxVal) continue;
            int idx = static_cast<int>((v - minVal) / width);
            if (idx == bins) idx = bins - 1;
            const double lo = minVal + idx * width;
            const double hi = (idx == bins - 1) ? maxVal : lo + width;
            HistogramRange r{lo, hi};
            auto* node = data_.find(r);
            if (node) node->value++;
            else      data_.insert(r, 1);
        }
    }

    template<typename F>
    void forEachBin(F f) const {
        data_.traverseByFormat("1K2", f);
    }

    int countFor(const HistogramRange& range) const {
        const auto* node = data_.find(range);
        return node ? node->value : 0;
    }

    void clear() { data_.clear(); }

private:
    BinaryTree<HistogramRange, int> data_;
};

#endif // HISTOGRAM_H
