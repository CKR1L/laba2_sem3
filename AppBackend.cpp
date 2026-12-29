#include "AppBackend.h"
#include "Test.h"
#include "AlphabeticalIndexTest.h"
#include "AVLTree_test.h"
#include "Histogram_test.h"
#include "Benchmark.h"

#include <QFile>
#include <QDebug>
#include <QSaveFile>
#include <QRegularExpression>
#include <QStringList>
#include <QIODevice>
#include <QUrl>
#include <QByteArray>
#include <QStringConverter>
#include <QVariantMap>

#include <sstream>
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>

namespace {
int integerFrom(const QString& input, const char* name) {
    bool ok = false;
    const int result = input.trimmed().toInt(&ok);
    if (!ok) throw std::invalid_argument(std::string("Неверный ввод: ") + name);
    return result;
}

void printSubtree(std::ostream& out, const BinaryNode<int, int>* node,
                  const std::string& prefix, const std::string& path) {
    if (!node) return;
    const int children = (node->left ? 1 : 0) + (node->right ? 1 : 0);
    int seen = 0;
    auto printChild = [&](const char* side, const UnqPtr<BinaryNode<int, int>>& child,
                          int direction) {
        if (!child) return;
        const bool isLast = ++seen == children;
        const std::string nextPath = path.empty() ? std::to_string(direction)
                                                  : path + "/" + std::to_string(direction);
        out << prefix << (isLast ? "+- " : "|  ") << '[' << side << "] "
            << child->key << ": " << child->value << " (путь: " << nextPath << ")\n";
        printSubtree(out, child.get(), prefix + (isLast ? "   " : "|  "), nextPath);
    };
    printChild("L", node->left, 0);
    printChild("R", node->right, 1);
}

std::string treeView(const BinaryTree<int, int>& tree) {
    if (!tree.roottree()) return "(пустое дерево)\n";
    std::ostringstream out;
    out << tree.roottree()->key << ": " << tree.roottree()->value << " (путь: /)\n";
    printSubtree(out, tree.roottree(), "", "");
    return out.str();
}

QString asQtString(const std::string& text) {
    return QString::fromUtf8(text.c_str(), static_cast<qsizetype>(text.size()));
}

}

AppBackend::AppBackend(QObject* parent) : QObject(parent) {}

QString AppBackend::indexSummary() const {
    std::ostringstream output;
    output << (useAvl_ ? "Алгоритм: AVL (с балансировкой)" : "Алгоритм: BST (без балансировки)") << '\n';
    if (useAvl_) {
        output << "Страниц: " << index_.pageCount()
            << ", уникальных слов: " << index_.uniqueWords()
            << ", высота дерева: " << index_.treeHeight() << "\n\n"
            << index_.toString();
    } else {
        output << "Страниц: " << bstIndex_.pageCount()
            << ", уникальных слов: " << bstIndex_.uniqueWords()
            << ", высота дерева: " << bstIndex_.treeHeight() << "\n\n"
            << bstIndex_.toString();
    }
    return asQtString(output.str());
}

QString AppBackend::executeTree(int command, const QString& argument1,
                                const QString& argument2) {
    try {
        std::ostringstream output;
        switch (command) {
        case 1: {
            const int key = integerFrom(argument1, "ключ");
            const int value = integerFrom(argument2, "значение");
            const bool existed = tree_.contains(key);
            tree_.insert(key, value);
            output << (existed ? "Значение обновлено.\n" : "Пара добавлена.\n")
                   << treeView(tree_);
            break;
        }
        case 2: {
            const int key = integerFrom(argument1, "ключ");
            if (auto* node = tree_.find(key))
                output << "Найдено: " << node->key << ": " << node->value << '\n';
            else output << "Ключ не найден.\n";
            break;
        }
        case 3: {
            const int key = integerFrom(argument1, "ключ");
            output << (tree_.remove(key) ? "Пара удалена.\n" : "Ключ не найден.\n")
                   << treeView(tree_);
            break;
        }
        case 4: {
            const std::string path = argument1.trimmed().toStdString();
            if (path.empty()) throw std::invalid_argument("Укажите путь (например, 0/1 или /)");
            output << (tree_.removeByPath(path) ? "Поддерево удалено.\n" : "Путь не найден.\n")
                   << treeView(tree_);
            break;
        }
        case 5:
            output << tree_.savePreorder() << '\n';
            break;
        case 6:
            tree_.traverse102([&](const int& key, const int& value) {
                output << key << ": " << value << '\n';
            });
            break;
        case 7:
            tree_.loadParentPairs(argument1.toStdString());
            output << "Дерево загружено.\n" << treeView(tree_);
            break;
        case 8: {
            auto mapped = tree_.map([](const int& value) { return value * 2; });
            mapped.traverse102([&](const int& key, const int& value) {
                output << key << ": " << value << '\n';
            });
            break;
        }
        case 9:
            output << "Сумма значений = "
                   << tree_.reduce([](int sum, const int&, const int& value) {
                          return sum + value;
                      }, 0) << '\n';
            break;
        case 10: {
            const int key = integerFrom(argument1, "ключ");
            auto subtree = tree_.extractSubtree(key);
            output << treeView(subtree);
            break;
        }
        case 11:
            output << treeView(tree_);
            break;
        default:
            throw std::invalid_argument("Неизвестная команда BST");
        }
        return asQtString(output.str());
    } catch (const std::exception& error) {
        return asQtString(std::string("Ошибка: ") + error.what());
    }
}

QString AppBackend::clearTree() {
    tree_.clear();
    return QStringLiteral("Дерево очищено.");
}

QString AppBackend::buildIndex(const QString& text, int pageSize, bool useAvl) {
    try {
        if (pageSize < 2) throw std::invalid_argument("Размер страницы должен быть не менее 2");
        const std::string source = text.toUtf8().toStdString();
        if (useAvl) index_.build(source, static_cast<std::size_t>(pageSize));
        else bstIndex_.build(source, static_cast<std::size_t>(pageSize));
        useAvl_ = useAvl;
        return indexSummary();
    } catch (const std::exception& error) {
        return asQtString(std::string("Ошибка: ") + error.what());
    }
}

QVariantMap AppBackend::buildIndexFromFile(const QUrl& fileUrl, int pageSize, bool useAvl) {
    try {
        if (!fileUrl.isLocalFile()) throw std::invalid_argument("Выбери локальный файл");
        if (pageSize < 2) throw std::invalid_argument("Размер страницы должен быть не менее 2");
        QFile file(fileUrl.toLocalFile());
        if (!file.open(QIODevice::ReadOnly))
            return {{"ok", false}, {"message", file.errorString()}};
        const QByteArray bytes = file.readAll();
        if (file.error() != QFile::NoError)
            return {{"ok", false}, {"message", file.errorString()}};
        QStringDecoder decoder(QStringDecoder::Utf8);
        const QString text = decoder.decode(bytes);
        if (decoder.hasError()) throw std::invalid_argument("Текст должен быть в UTF-8");
        const QString message = buildIndex(text, pageSize, useAvl);
        if (message.startsWith(QStringLiteral("Ошибка: ")))
            return {{"ok", false}, {"message", message}};
        return {{"ok", true}, {"text", text}, {"message", message}};
    } catch (const std::exception& error) {
        return {{"ok", false}, {"message", asQtString(std::string("Ошибка: ") + error.what())}};
    }
}

QString AppBackend::findWord(const QString& word) const {
    try {
        const std::string key = word.trimmed().toUtf8().toStdString();
        if (useAvl_ ? !index_.contains(key) : !bstIndex_.contains(key))
            return QStringLiteral("Слово не найдено.");
        std::ostringstream output;
        output << key << " — ";
        const auto& pages = useAvl_ ? index_.pagesOf(key) : bstIndex_.pagesOf(key);
        for (std::size_t i = 0; i < pages.getSize(); ++i) {
            if (i) output << ", ";
            output << pages[i];
        }
        return asQtString(output.str());
    } catch (const std::exception& error) {
        return asQtString(std::string("Ошибка: ") + error.what());
    }
}

QString AppBackend::showPage(int pageNumber) const {
    try {
        if (pageNumber <= 0) throw std::out_of_range("Номер страницы должен быть положительным");
        const auto& words = useAvl_ ? index_.wordsOnPage(static_cast<std::size_t>(pageNumber))
                                    : bstIndex_.wordsOnPage(static_cast<std::size_t>(pageNumber));
        std::string text;
        for (std::size_t i = 0; i < words.getSize(); ++i) {
            if (i) text += ' ';
            text += words[i];
        }
        return asQtString(text);
    } catch (const std::exception& error) {
        return asQtString(std::string("Ошибка: ") + error.what());
    }
}

namespace {
DynamicArray<double> parseNumbers(const QString& input) {
    DynamicArray<double> numbers;
    // Запятые здесь разделители, дробная часть записывается через точку.
    const QStringList tokens = input.split(QRegularExpression(QStringLiteral("[,;\\s]+")),
                                           Qt::SkipEmptyParts);
    for (const QString& token : tokens) {
        bool ok = false;
        const double value = token.toDouble(&ok);
        if (!ok || !std::isfinite(value))
            throw std::invalid_argument("Неверное число: " + token.toStdString());
        numbers.append(value);
    }
    if (numbers.isEmpty()) throw std::invalid_argument("Нет чисел для построения гистограммы");
    return numbers;
}

QVariantList histogramToVariant(const Histogram& histogram) {
    QVariantList data;
    histogram.forEachBin([&](const HistogramRange& r, const int& count) {
        data.append(QVariantMap{{"min", r.min}, {"max", r.max}, {"count", count}});
    });
    return data;
}
}

QVariantList AppBackend::buildHistogramAuto(const QString& numbers, int bins) {
    try {
        const auto values = parseNumbers(numbers);
        if (bins <= 0) throw std::invalid_argument("bins должен быть положительным");
        double mn = values[0], mx = values[0];
        for (double v : values) { mn = std::min(mn, v); mx = std::max(mx, v); }
        histogram_.build(values, bins, mn, mx);
        return histogramToVariant(histogram_);
    } catch (const std::exception& error) {
        qWarning() << "Histogram auto error:" << error.what();
        return {};
    }
}

QVariantList AppBackend::buildHistogramRange(const QString& numbers, int bins,
                                             double minValue, double maxValue) {
    try {
        const auto values = parseNumbers(numbers);
        if (bins <= 0 || !std::isfinite(minValue) || !std::isfinite(maxValue))
            throw std::invalid_argument("Некорректный диапазон или число интервалов");
        histogram_.build(values, bins, minValue, maxValue);
        return histogramToVariant(histogram_);
    } catch (const std::exception& error) {
        qWarning() << "Histogram range error:" << error.what();
        return {};
    }
}

QVariantMap AppBackend::buildHistogramFromFile(const QUrl& fileUrl, int bins) {
    try {
        if (!fileUrl.isLocalFile()) throw std::invalid_argument("Можно открыть только локальный файл");
        QFile file(fileUrl.toLocalFile());
        if (!file.open(QIODevice::ReadOnly))
            return {{"ok", false}, {"message", file.errorString()}};
        const QByteArray bytes = file.readAll();
        if (file.error() != QFile::NoError)
            return {{"ok", false}, {"message", file.errorString()}};
        QStringDecoder decoder(QStringDecoder::Utf8);
        const QString text = decoder.decode(bytes);
        if (decoder.hasError()) throw std::invalid_argument("Файл должен быть в UTF-8");
        const auto values = parseNumbers(text);
        if (bins <= 0) throw std::invalid_argument("Количество интервалов должно быть больше 0");
        double mn = values[0], mx = values[0];
        for (double v : values) { mn = std::min(mn, v); mx = std::max(mx, v); }
        histogram_.build(values, bins, mn, mx);
        return {{"ok", true}, {"text", text}, {"data", histogramToVariant(histogram_)},
                {"message", QStringLiteral("Загружено чисел: %1. Диапазон [%2; %3], интервалов: %4")
                                .arg(static_cast<qulonglong>(values.getSize())).arg(mn).arg(mx).arg(bins)}};
    } catch (const std::exception& error) {
        return {{"ok", false}, {"message", asQtString(std::string("Ошибка: ") + error.what())}};
    }
}

void AppBackend::clearHistogram() { histogram_.clear(); }

QString AppBackend::benchmarkTree(int n, int repeats) {
    try {
        const auto result = lr2bench::treeBenchmark(n, repeats);
        if (lastBenchCsv_.empty()) lastBenchCsv_ = result.csv;
        else lastBenchCsv_ += result.csv.substr(lr2bench::csvHeader().size());
        return asQtString(result.report);
    } catch (const std::exception& e) { return asQtString(std::string("Ошибка: ") + e.what()); }
}
QString AppBackend::benchmarkIndex(int n, int repeats) {
    try {
        const auto result = lr2bench::indexBenchmark(n, repeats);
        if (lastBenchCsv_.empty()) lastBenchCsv_ = result.csv;
        else lastBenchCsv_ += result.csv.substr(lr2bench::csvHeader().size());
        return asQtString(result.report);
    } catch (const std::exception& e) { return asQtString(std::string("Ошибка: ") + e.what()); }
}
QString AppBackend::benchmarkHistogram(int n, int bins, int repeats) {
    try {
        const auto result = lr2bench::histogramBenchmark(n, bins, repeats);
        if (lastBenchCsv_.empty()) lastBenchCsv_ = result.csv;
        else lastBenchCsv_ += result.csv.substr(lr2bench::csvHeader().size());
        return asQtString(result.report);
    } catch (const std::exception& e) { return asQtString(std::string("Ошибка: ") + e.what()); }
}

QString AppBackend::saveBenchmarksCsv(const QUrl& fileUrl) const {
    if (lastBenchCsv_.empty()) return QStringLiteral("Сначала запусти бенчмарк.");
    if (!fileUrl.isLocalFile()) return QStringLiteral("Ошибка: нужен локальный файл.");
    QSaveFile file(fileUrl.toLocalFile());
    if (!file.open(QIODevice::WriteOnly)) return QStringLiteral("Ошибка: ") + file.errorString();
    const QByteArray bytes = QByteArray::fromStdString(lastBenchCsv_);
    if (file.write(bytes) != bytes.size() || !file.commit())
        return QStringLiteral("Ошибка сохранения CSV: ") + file.errorString();
    return QStringLiteral("CSV сохранён: ") + fileUrl.toLocalFile();
}

QString AppBackend::runAllTests() const {
    try {
        runTests();
        runAlphabeticalIndexTests();
        runAVLTreeTests();
        runHistogramTests();
        return QStringLiteral("Все тесты BST, AVL, указателя и бенчмарков пройдены.");
    } catch (const std::exception& error) {
        return asQtString(std::string("Ошибка тестирования: ") + error.what());
    }
}
