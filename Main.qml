import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtQuick.Dialogs

ApplicationWindow {
    id: window
    width: 1040
    height: 760
    minimumWidth: 700
    minimumHeight: 560
    visible: true
    title: "ЛР-2 — Дерево поиска и алфавитный указатель"

    function rebuildHistogram(data) {
        histModel.clear()
        if (!data || data.length === 0)
            return
        let maxC = 1
        for (let i = 0; i < data.length; ++i)
            maxC = Math.max(maxC, data[i].count)
        for (let i = 0; i < data.length; ++i) {
            histModel.append({
                label: "[" + Number(data[i].min).toFixed(2) +
                       ", " + Number(data[i].max).toFixed(2) + ")",
                count: data[i].count,
                frac:  data[i].count / maxC
            })
        }
    }

    header: ToolBar {
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 16
            anchors.rightMargin: 16
            Label {
                text: "Лабораторная работа №2"
                font.bold: true
                font.pixelSize: 18
            }
            Item { Layout.fillWidth: true }
            Button {
                text: "Запустить тесты"
                onClicked: {
                    messageDialog.message = backend.runAllTests()
                    messageDialog.open()
                }
            }
        }
    }

    Dialog {
        id: messageDialog
        parent: Overlay.overlay
        anchors.centerIn: parent
        modal: true
        title: "Автотесты"
        standardButtons: Dialog.Ok
        property string message: ""
        contentItem: Label {
            text: messageDialog.message
            wrapMode: Text.WordWrap
            width: 440
        }
    }


    FileDialog {
        id: textFileDialog
        title: "Выбери текстовый файл"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Текстовые файлы (*.txt)", "Все файлы (*)"]

        onAccepted: {
            const result = backend.buildIndexFromFile(selectedFile, pageSizeInput.value, indexChoice.currentIndex === 1)
            if (result.ok) {
                inputText.text = result.text
                indexResult.text = result.message
                fileStatus.text = "Загружен файл: " + selectedFile.toString()
            } else {
                indexResult.text = result.message
                fileStatus.text = "Не удалось загрузить файл"
            }
        }
        onRejected: fileStatus.text = "Выбор файла отменён"
    }


    FileDialog {
        id: histFileDialog
        title: "Открыть файл с числами"
        fileMode: FileDialog.OpenFile
        nameFilters: ["Текстовые файлы (*.txt)", "Все файлы (*)"]
        onAccepted: {
            const result = backend.buildHistogramFromFile(selectedFile, histBins.value)
            histStatus.text = result.message
            if (result.ok) {
                histInput.text = result.text
                rebuildHistogram(result.data)
            }
        }
    }

    FileDialog {
        id: benchmarkCsvDialog
        title: "Сохранить результаты бенчмарка"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "csv"
        nameFilters: ["CSV (*.csv)"]
        onAccepted: benchmarkStatus.text = backend.saveBenchmarksCsv(selectedFile)
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 16
        spacing: 12

        TabBar {
            id: tabs
            Layout.fillWidth: true
            TabButton { text: "Бинарное дерево поиска" }
            TabButton { text: "Алфавитный указатель" }
            TabButton { text: "Гистограмма" }
            TabButton { text: "Бенчмарки" }
        }

        StackLayout {
            currentIndex: tabs.currentIndex
            Layout.fillWidth: true
            Layout.fillHeight: true


            Item {
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label {
                        text: "Операции с BinaryTree<int, int>"
                        font.bold: true
                    }
                    ComboBox {
                        id: treeAction
                        Layout.fillWidth: true
                        model: [
                            "1. Вставить пару или обновить значение",
                            "2. Найти по ключу",
                            "3. Удалить по ключу",
                            "4. Удалить поддерево по пути",
                            "5. Сериализация preorder (K12)",
                            "6. Обход in-order (1K2)",
                            "7. Загрузить parent pairs",
                            "8. map — умножить значения на 2",
                            "9. reduce — сумма значений",
                            "10. Извлечь поддерево по ключу",
                            "11. Показать дерево визуально"
                        ]
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: treeAction.currentIndex === 0 ? "Укажи ключ и значение." :
                              treeAction.currentIndex === 3 ? "В аргументе 1 введи путь: 0/1 или / для корня." :
                              treeAction.currentIndex === 6 ? "В аргументе 1 введи строки: 5 50 <- null, затем 3 30 <- 5 и т. д." :
                              "Для поиска, удаления или извлечения поддерева введи ключ в аргумент 1."
                        color: "#64748b"
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Аргумент 1:" }
                        TextArea {
                            id: firstArgument
                            Layout.fillWidth: true
                            Layout.preferredHeight: treeAction.currentIndex === 6 ? 95 : 42
                            placeholderText: "Ключ / путь / parent pairs"
                            wrapMode: TextEdit.Wrap
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Аргумент 2:" }
                        TextField {
                            id: secondArgument
                            Layout.fillWidth: true
                            placeholderText: "Значение (только для вставки)"
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: "Выполнить"
                            onClicked: treeResult.text = backend.executeTree(
                                           treeAction.currentIndex + 1,
                                           firstArgument.text, secondArgument.text)
                        }
                        Button {
                            text: "Показать дерево"
                            onClicked: treeResult.text = backend.executeTree(11, "", "")
                        }
                        Button {
                            text: "Очистить дерево"
                            onClicked: treeResult.text = backend.clearTree()
                        }
                    }
                    Label { text: "Результат:"; font.bold: true }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        TextArea {
                            id: treeResult
                            readOnly: true
                            selectByMouse: true
                            font.family: "Monospace"
                            text: "Дерево пока пустое. Добавь пару ключ–значение."
                            wrapMode: TextEdit.NoWrap
                        }
                    }
                }
            }


            Item {
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label {
                        text: "Алфавитный указатель на BinaryTree<string, DynamicArray<size_t>>"
                        font.bold: true
                    }
                    Label {
                        text: "Первая страница — 1/2 нормы, каждая десятая — 3/4. Размер в символах."
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                        color: "#64748b"
                    }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 135
                        clip: true
                        TextArea {
                            id: inputText
                            placeholderText: "Введи текст для построения указателя..."
                            text: "кот дом кот яблоко дом дерево кот"
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                        }
                    }
                    RowLayout {
                        Label { text: "Структура:" }
                        ComboBox {
                            id: indexChoice
                            model: ["Обычное BST", "AVL (с балансировкой)"]
                            currentIndex: 1
                            Layout.preferredWidth: 230
                        }
                    }
                    RowLayout {
                        Label { text: "Размер страницы (символов):" }
                        SpinBox {
                            id: pageSizeInput
                            from: 2
                            to: 100000
                            value: 20
                            editable: true
                        }
                        Button {
                            text: "Построить указатель"
                            onClicked: indexResult.text = backend.buildIndex(inputText.text, pageSizeInput.value, indexChoice.currentIndex === 1)
                        }
                        Button {
                            text: "Открыть .txt"
                            onClicked: {
                                fileStatus.text = "Открываю окно выбора файла..."
                                textFileDialog.open()
                            }
                        }
                    }
                    Label {
                        id: fileStatus
                        Layout.fillWidth: true
                        text: "Файл ещё не выбран"
                        color: "#64748b"
                        wrapMode: Text.WordWrap
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        TextField {
                            id: wordInput
                            Layout.fillWidth: true
                            placeholderText: "Найти слово (например, кот)"
                        }
                        Button {
                            text: "Найти"
                            onClicked: indexResult.text = backend.findWord(wordInput.text)
                        }
                        Label { text: "Страница:" }
                        SpinBox {
                            id: pageInput
                            from: 1
                            to: 100000
                            value: 1
                            editable: true
                        }
                        Button {
                            text: "Показать"
                            onClicked: indexResult.text = backend.showPage(pageInput.value)
                        }
                    }
                    Label { text: "Результат:"; font.bold: true }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        TextArea {
                            id: indexResult
                            readOnly: true
                            selectByMouse: true
                            font.family: "Monospace"
                            text: "Введи текст и нажми «Построить указатель»."
                            wrapMode: TextEdit.Wrap
                        }
                    }
                }
            }


            Item {
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 10

                    Label {
                        text: "Гистограмма на BinaryTree<HistogramRange, int>"
                        font.bold: true
                    }
                    Label {
                        text: "Числа через запятую, точку с запятой или пробел. Диапазон делится на N интервалов."
                        wrapMode: Text.WordWrap
                        Layout.fillWidth: true
                        color: "#64748b"
                    }

                    ScrollView {
                        Layout.fillWidth: true
                        Layout.preferredHeight: 80
                        clip: true
                        TextArea {
                            id: histInput
                            text: "1, 2, 2, 3, 3, 3, 4, 4, 5, 7, 8, 8, 9, 10"
                            selectByMouse: true
                            wrapMode: TextEdit.Wrap
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Интервалов (bins):" }
                        SpinBox {
                            id: histBins
                            from: 1
                            to: 100
                            value: 5
                            editable: true
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: "Построить (авто)"
                            onClicked: rebuildHistogram(
                                backend.buildHistogramAuto(histInput.text, histBins.value))
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Label { text: "Диапазон: [" }
                        TextField { id: histMin; text: "0";  Layout.preferredWidth: 80 }
                        Label { text: ";" }
                        TextField { id: histMax; text: "10"; Layout.preferredWidth: 80 }
                        Label { text: "]" }
                        Button {
                            text: "Построить по диапазону"
                            onClicked: rebuildHistogram(
                                backend.buildHistogramRange(
                                    histInput.text, histBins.value,
                                    Number(histMin.text), Number(histMax.text)))
                        }
                        Item { Layout.fillWidth: true }
                        Button {
                            text: "Очистить"
                            onClicked: {
                                histModel.clear()
                                backend.clearHistogram()
                            }
                        }
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: "Открыть .txt с числами"
                            onClicked: histFileDialog.open()
                        }
                        Label {
                            id: histStatus
                            text: "Файл чисел не выбран"
                            Layout.fillWidth: true
                            wrapMode: Text.WordWrap
                            color: "#64748b"
                        }
                    }

                    Label { text: "Распределение:"; font.bold: true }

                    ListModel { id: histModel }

                    RowLayout {
                        Layout.fillWidth: true
                        Label {
                            text: "Интервал"
                            font.bold: true
                            Layout.preferredWidth: 220
                        }
                        Label {
                            text: "Частота"
                            font.bold: true
                            Layout.fillWidth: true
                        }
                        Label {
                            text: "Кол-во"
                            font.bold: true
                            Layout.preferredWidth: 70
                            horizontalAlignment: Text.AlignRight
                        }
                    }

                    ScrollView {
                        id: histScroll
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true

                        Column {
                            spacing: 4
                            width: histScroll.availableWidth

                            Repeater {
                                model: histModel
                                delegate: RowLayout {
                                    width: parent.width
                                    spacing: 8

                                    Label {
                                        text: model.label
                                        font.family: "Monospace"
                                        Layout.preferredWidth: 220
                                    }
                                    Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredHeight: 20
                                        color: "#e5e7eb"
                                        radius: 3
                                        Rectangle {
                                            width: parent.width * model.frac
                                            height: parent.height
                                            color: "#3b82f6"
                                            radius: 3
                                        }
                                    }
                                    Label {
                                        text: model.count
                                        Layout.preferredWidth: 70
                                        horizontalAlignment: Text.AlignRight
                                    }
                                }
                            }

                            Label {
                                visible: histModel.count === 0
                                text: "Нет данных. Нажмите «Построить»."
                                color: "#94a3b8"
                                font.italic: true
                            }
                        }
                    }
                }
            }

            Item {
                ColumnLayout {
                    anchors.fill: parent
                    spacing: 12
                    Label {
                        text: "Замеры производительности: BST, AVL и линейный поиск"
                        font.bold: true
                    }
                    Label {
                        Layout.fillWidth: true
                        wrapMode: Text.WordWrap
                        text: "Сравниваются средние времена построения и поиска. Входные данные: по возрастанию, убыванию и в случайном порядке."
                        color: "#64748b"
                    }
                    RowLayout {
                        Label { text: "Размер N:" }
                        SpinBox {
                            id: benchN
                            from: 10; to: 5000; value: 1000; editable: true
                        }
                        Label { text: "Повторы:" }
                        SpinBox {
                            id: benchRepeats
                            from: 1; to: 5; value: 3; editable: true
                        }
                        Label { text: "Интервалов для гистограммы:" }
                        SpinBox {
                            id: benchBins
                            from: 1; to: 1000; value: 80; editable: true
                        }
                    }
                    RowLayout {
                        Layout.fillWidth: true
                        Button {
                            text: "Бенчмарк дерева"
                            onClicked: benchResult.text = backend.benchmarkTree(benchN.value, benchRepeats.value)
                        }
                        Button {
                            text: "Бенчмарк указателя"
                            onClicked: benchResult.text = backend.benchmarkIndex(benchN.value, benchRepeats.value)
                        }
                        Button {
                            text: "Бенчмарк гистограммы"
                            onClicked: benchResult.text = backend.benchmarkHistogram(benchN.value, benchBins.value, benchRepeats.value)
                        }

                    }

                    Label { text: "Результаты (миллисекунды):"; font.bold: true }
                    ScrollView {
                        Layout.fillWidth: true
                        Layout.fillHeight: true
                        clip: true
                        TextArea {
                            id: benchResult
                            readOnly: true
                            selectByMouse: true
                            font.family: "Monospace"
                            wrapMode: TextEdit.NoWrap
                            text: "Выбери режим и нажми кнопку бенчмарка."
                        }
                    }
                }
            }
        }
    }
}