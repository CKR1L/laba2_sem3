#ifndef APP_BACKEND_H
#define APP_BACKEND_H

#include <QObject>
#include <QString>
#include <QUrl>
#include <QVariantMap>
#include "BinaryTree.h"
#include "AlphaPtr.h"
#include "Histogram.h"
#include <QVariantList>

// Мост между Qt Quick (QML) и структурами данных из лабораторных.
class AppBackend : public QObject {
    Q_OBJECT
public:
    explicit AppBackend(QObject* parent = nullptr);

    // Команды 1..11 из существовавшего консольного main.cpp.
    Q_INVOKABLE QString executeTree(int command, const QString& argument1 = {},
                                    const QString& argument2 = {});
    Q_INVOKABLE QString clearTree();

    Q_INVOKABLE QString buildIndex(const QString& text, int pageSize, bool useAvl);
    // Читает локальный UTF-8 файл и строит по нему указатель.
    // Возвращает {ok, message, text} для Qt Quick.
    Q_INVOKABLE QVariantMap buildIndexFromFile(const QUrl& fileUrl, int pageSize, bool useAvl);
    Q_INVOKABLE QString findWord(const QString& word) const;
    Q_INVOKABLE QString showPage(int pageNumber) const;

    Q_INVOKABLE QVariantList buildHistogramAuto(const QString& numbers, int bins);
    Q_INVOKABLE QVariantList buildHistogramRange(const QString& numbers, int bins,
                                                 double minValue, double maxValue);
    Q_INVOKABLE QVariantMap buildHistogramFromFile(const QUrl& fileUrl, int bins);
    Q_INVOKABLE void clearHistogram();

    Q_INVOKABLE QString benchmarkTree(int n, int repeats);
    Q_INVOKABLE QString benchmarkIndex(int n, int repeats);
    Q_INVOKABLE QString benchmarkHistogram(int n, int bins, int repeats);
    Q_INVOKABLE QString saveBenchmarksCsv(const QUrl& fileUrl) const;
    Q_INVOKABLE QString runAllTests() const;

private:
    QString indexSummary() const;

    BinaryTree<int, int> tree_;
    AlphabeticalIndex index_; // AVL — основной вариант
    BSTAlphabeticalIndex bstIndex_; // для переключения и сравнения
    bool useAvl_ = true;
    Histogram histogram_;
    std::string lastBenchCsv_;
};

#endif
