#include "MainWindow.hpp"
#include "CompositeKey.hpp"
#include "CsvIO.hpp"

#include <QWidget>
#include <QAbstractItemView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QPushButton>
#include <QTableWidget>
#include <QTableWidgetItem>
#include <QComboBox>
#include <QLineEdit>
#include <QSpinBox>
#include <QLabel>
#include <QGroupBox>
#include <QHeaderView>
#include <QMessageBox>
#include <QInputDialog>
#include <QFileDialog>
#include <QStatusBar>
#include <QString>
#include <QByteArray>
#include <string>

static std::string ToUtf8(const QString& value) {
    const QByteArray bytes = value.toUtf8();
    return std::string(bytes.constData(), static_cast<std::size_t>(bytes.size()));
}

static QString FromUtf8(const std::string& value) {
    return QString::fromUtf8(value.c_str(), static_cast<qsizetype>(value.size()));
}

MainWindow::MainWindow(QWidget* parent)
    : QMainWindow(parent), peopleTable_(nullptr), resultsTable_(nullptr), benchmarkTable_(nullptr),
      fieldCombo_(nullptr), algorithmCombo_(nullptr), searchInput_(nullptr),
      yearFrom_(nullptr), yearTo_(nullptr), statusLabel_(nullptr) {
    setWindowTitle(QStringLiteral("Лабораторная работа №2: индексирование данных"));
    resize(1120, 820);
    BuildInterface();
    LoadSampleData();
    RefreshPeopleTable();
    statusBar()->showMessage(QStringLiteral("Готово. Исходная коллекция не сортируется при построении индексов."));
}

void MainWindow::BuildInterface() {
    QWidget* central = new QWidget(this);
    QVBoxLayout* root = new QVBoxLayout(central);

    QHBoxLayout* dataButtons = new QHBoxLayout();
    QPushButton* sampleButton = new QPushButton(QStringLiteral("Загрузить пример"));
    QPushButton* addButton = new QPushButton(QStringLiteral("Добавить Person"));
    QPushButton* removeButton = new QPushButton(QStringLiteral("Удалить выбранного"));
    QPushButton* loadButton = new QPushButton(QStringLiteral("Импорт CSV"));
    QPushButton* saveButton = new QPushButton(QStringLiteral("Экспорт CSV"));
    dataButtons->addWidget(sampleButton);
    dataButtons->addWidget(addButton);
    dataButtons->addWidget(removeButton);
    dataButtons->addWidget(loadButton);
    dataButtons->addWidget(saveButton);
    root->addLayout(dataButtons);

    QGroupBox* sourceBox = new QGroupBox(QStringLiteral("Исходная коллекция Person"));
    QVBoxLayout* sourceLayout = new QVBoxLayout(sourceBox);
    peopleTable_ = new QTableWidget(0, 4, sourceBox);
    peopleTable_->setHorizontalHeaderItem(0, new QTableWidgetItem(QStringLiteral("ID")));
    peopleTable_->setHorizontalHeaderItem(1, new QTableWidgetItem(QStringLiteral("Имя")));
    peopleTable_->setHorizontalHeaderItem(2, new QTableWidgetItem(QStringLiteral("Фамилия")));
    peopleTable_->setHorizontalHeaderItem(3, new QTableWidgetItem(QStringLiteral("Год рождения")));
    peopleTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    peopleTable_->setSelectionBehavior(QAbstractItemView::SelectRows);
    peopleTable_->setSelectionMode(QAbstractItemView::SingleSelection);
    peopleTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    sourceLayout->addWidget(peopleTable_);
    root->addWidget(sourceBox, 3);

    QGroupBox* searchBox = new QGroupBox(QStringLiteral("Поиск"));
    QGridLayout* searchLayout = new QGridLayout(searchBox);
    fieldCombo_ = new QComboBox(searchBox);
    fieldCombo_->addItem(QStringLiteral("Имя"));
    fieldCombo_->addItem(QStringLiteral("Фамилия"));
    fieldCombo_->addItem(QStringLiteral("Год рождения"));
    fieldCombo_->addItem(QStringLiteral("Составной ключ: имя|фамилия|год"));
    algorithmCombo_ = new QComboBox(searchBox);
    algorithmCombo_->addItem(QStringLiteral("Обычное бинарное дерево"));
    algorithmCombo_->addItem(QStringLiteral("Сбалансированное бинарное дерево"));
    algorithmCombo_->addItem(QStringLiteral("Бинарный поиск по отсортированной последовательности"));
    searchInput_ = new QLineEdit(searchBox);
    searchInput_->setPlaceholderText(QStringLiteral("Для составного ключа: Иван|Иванов|2003"));
    QPushButton* exactButton = new QPushButton(QStringLiteral("Точный поиск"));
    yearFrom_ = new QSpinBox(searchBox);
    yearTo_ = new QSpinBox(searchBox);
    yearFrom_->setRange(0, 3000);
    yearTo_->setRange(0, 3000);
    yearFrom_->setValue(2000);
    yearTo_->setValue(2010);
    QPushButton* rangeButton = new QPushButton(QStringLiteral("Поиск по диапазону года"));
    searchLayout->addWidget(new QLabel(QStringLiteral("Поле")), 0, 0);
    searchLayout->addWidget(fieldCombo_, 0, 1);
    searchLayout->addWidget(new QLabel(QStringLiteral("Алгоритм")), 0, 2);
    searchLayout->addWidget(algorithmCombo_, 0, 3);
    searchLayout->addWidget(new QLabel(QStringLiteral("Значение")), 1, 0);
    searchLayout->addWidget(searchInput_, 1, 1, 1, 3);
    searchLayout->addWidget(exactButton, 1, 4);
    searchLayout->addWidget(new QLabel(QStringLiteral("Год от")), 2, 0);
    searchLayout->addWidget(yearFrom_, 2, 1);
    searchLayout->addWidget(new QLabel(QStringLiteral("до")), 2, 2);
    searchLayout->addWidget(yearTo_, 2, 3);
    searchLayout->addWidget(rangeButton, 2, 4);
    root->addWidget(searchBox);

    QGroupBox* resultBox = new QGroupBox(QStringLiteral("Результат поиска"));
    QVBoxLayout* resultLayout = new QVBoxLayout(resultBox);
    resultsTable_ = new QTableWidget(0, 5, resultBox);
    resultsTable_->setHorizontalHeaderItem(0, new QTableWidgetItem(QStringLiteral("Позиция")));
    resultsTable_->setHorizontalHeaderItem(1, new QTableWidgetItem(QStringLiteral("ID")));
    resultsTable_->setHorizontalHeaderItem(2, new QTableWidgetItem(QStringLiteral("Имя")));
    resultsTable_->setHorizontalHeaderItem(3, new QTableWidgetItem(QStringLiteral("Фамилия")));
    resultsTable_->setHorizontalHeaderItem(4, new QTableWidgetItem(QStringLiteral("Год рождения")));
    resultsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    resultsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    resultLayout->addWidget(resultsTable_);
    root->addWidget(resultBox, 2);

    QHBoxLayout* benchmarkButtons = new QHBoxLayout();
    QPushButton* benchmarkButton = new QPushButton(QStringLiteral("Сравнить алгоритмы"));
    QPushButton* saveBenchmarkButton = new QPushButton(QStringLiteral("Сохранить бенчмарк CSV"));
    benchmarkButtons->addWidget(benchmarkButton);
    benchmarkButtons->addWidget(saveBenchmarkButton);
    root->addLayout(benchmarkButtons);

    benchmarkTable_ = new QTableWidget(0, 10, central);
    benchmarkTable_->setHorizontalHeaderItem(0, new QTableWidgetItem(QStringLiteral("Порядок")));
    benchmarkTable_->setHorizontalHeaderItem(1, new QTableWidgetItem(QStringLiteral("N")));
    benchmarkTable_->setHorizontalHeaderItem(2, new QTableWidgetItem(QStringLiteral("Построение BST, мс")));
    benchmarkTable_->setHorizontalHeaderItem(3, new QTableWidgetItem(QStringLiteral("Балансировка, мс")));
    benchmarkTable_->setHorizontalHeaderItem(4, new QTableWidgetItem(QStringLiteral("Сортировка+индекс, мс")));
    benchmarkTable_->setHorizontalHeaderItem(5, new QTableWidgetItem(QStringLiteral("Поиск BST, мс")));
    benchmarkTable_->setHorizontalHeaderItem(6, new QTableWidgetItem(QStringLiteral("Поиск balanced BST, мс")));
    benchmarkTable_->setHorizontalHeaderItem(7, new QTableWidgetItem(QStringLiteral("Бинарный поиск, мс")));
    benchmarkTable_->setHorizontalHeaderItem(8, new QTableWidgetItem(QStringLiteral("Высота BST")));
    benchmarkTable_->setHorizontalHeaderItem(9, new QTableWidgetItem(QStringLiteral("Высота balanced BST")));
    benchmarkTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    benchmarkTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    root->addWidget(benchmarkTable_, 2);

    statusLabel_ = new QLabel(QStringLiteral("Индексы ещё не построены"), central);
    root->addWidget(statusLabel_);
    setCentralWidget(central);

    connect(sampleButton, &QPushButton::clicked, this, [this]() {
        LoadSampleData(); RefreshPeopleTable();
        statusBar()->showMessage(QStringLiteral("Пример загружен, индексы перестроены"), 5000);
    });
    connect(addButton, &QPushButton::clicked, this, [this]() { AddPerson(); });
    connect(removeButton, &QPushButton::clicked, this, [this]() { RemoveSelectedPerson(); });
    connect(loadButton, &QPushButton::clicked, this, [this]() { LoadCsv(); });
    connect(saveButton, &QPushButton::clicked, this, [this]() { SaveCsv(); });
    connect(exactButton, &QPushButton::clicked, this, [this]() { RunExactSearch(); });
    connect(rangeButton, &QPushButton::clicked, this, [this]() { RunRangeSearch(); });
    connect(benchmarkButton, &QPushButton::clicked, this, [this]() { RunBenchmark(); });
    connect(saveBenchmarkButton, &QPushButton::clicked, this, [this]() { SaveBenchmarkCsv(); });
}

void MainWindow::LoadSampleData() {
    people_.Clear();
    people_.Add(Person(1, "Иван", "Иванов", 2003));
    people_.Add(Person(2, "Мария", "Петрова", 2004));
    people_.Add(Person(3, "Пётр", "Иванов", 2002));
    people_.Add(Person(4, "Анна", "Сидорова", 2005));
    people_.Add(Person(5, "Иван", "Петров", 2003));
    people_.Add(Person(6, "Олег", "Смирнов", 2001));
    people_.Add(Person(7, "Мария", "Иванова", 2004));
    RebuildSearch();
}

void MainWindow::RebuildSearch() {
    search_.reset(new PersonSearchService(people_));
    statusLabel_->setText(QStringLiteral("Записей: %1 | Индексы по имени, фамилии, году и составному ключу перестроены")
        .arg(static_cast<qulonglong>(people_.GetSize())));
}

void MainWindow::RefreshPeopleTable() {
    peopleTable_->setRowCount(static_cast<int>(people_.GetSize()));
    for (std::size_t i = 0; i < people_.GetSize(); ++i) {
        const Person& person = people_[i];
        peopleTable_->setItem(static_cast<int>(i), 0, new QTableWidgetItem(QString::number(person.id)));
        peopleTable_->setItem(static_cast<int>(i), 1, new QTableWidgetItem(FromUtf8(person.firstName)));
        peopleTable_->setItem(static_cast<int>(i), 2, new QTableWidgetItem(FromUtf8(person.lastName)));
        peopleTable_->setItem(static_cast<int>(i), 3, new QTableWidgetItem(QString::number(person.birthYear)));
    }
}

void MainWindow::ShowResults(const DynamicArray<std::size_t>& positions) {
    resultsTable_->setRowCount(static_cast<int>(positions.GetSize()));
    for (std::size_t i = 0; i < positions.GetSize(); ++i) {
        const std::size_t position = positions[i];
        const Person& person = search_->GetPerson(position);
        const int row = static_cast<int>(i);
        resultsTable_->setItem(row, 0, new QTableWidgetItem(QString::number(static_cast<qulonglong>(position))));
        resultsTable_->setItem(row, 1, new QTableWidgetItem(QString::number(person.id)));
        resultsTable_->setItem(row, 2, new QTableWidgetItem(FromUtf8(person.firstName)));
        resultsTable_->setItem(row, 3, new QTableWidgetItem(FromUtf8(person.lastName)));
        resultsTable_->setItem(row, 4, new QTableWidgetItem(QString::number(person.birthYear)));
    }
    statusBar()->showMessage(QStringLiteral("Найдено записей: %1").arg(static_cast<qulonglong>(positions.GetSize())), 6000);
}

SearchAlgorithm MainWindow::CurrentAlgorithm() const {
    if (algorithmCombo_->currentIndex() == 1) return SearchAlgorithm::BalancedTreeIndex;
    if (algorithmCombo_->currentIndex() == 2) return SearchAlgorithm::BinarySearch;
    return SearchAlgorithm::TreeIndex;
}

void MainWindow::RunExactSearch() {
    const QString text = searchInput_->text().trimmed();
    DynamicArray<std::size_t> found;
    if (text.isEmpty()) { QMessageBox::information(this, QStringLiteral("Поиск"), QStringLiteral("Введите значение для поиска.")); return; }
    const SearchAlgorithm algorithm = CurrentAlgorithm();
    const int field = fieldCombo_->currentIndex();
    if (field == 0) found = search_->FindFirstName(ToUtf8(text), algorithm);
    else if (field == 1) found = search_->FindLastName(ToUtf8(text), algorithm);
    else if (field == 2) {
        bool ok = false;
        const int year = text.toInt(&ok);
        if (!ok) { QMessageBox::warning(this, QStringLiteral("Поиск"), QStringLiteral("Год должен быть целым числом.")); return; }
        found = search_->FindBirthYear(year, algorithm);
    } else {
        const qsizetype firstSeparator = text.indexOf('|');
        const qsizetype secondSeparator = firstSeparator < 0 ? -1 : text.indexOf('|', firstSeparator + 1);
        if (firstSeparator < 0 || secondSeparator < 0) {
            QMessageBox::warning(this, QStringLiteral("Поиск"), QStringLiteral("Формат составного ключа: имя|фамилия|год.")); return;
        }
        bool ok = false;
        const int year = text.mid(secondSeparator + 1).trimmed().toInt(&ok);
        if (!ok) { QMessageBox::warning(this, QStringLiteral("Поиск"), QStringLiteral("Год в составном ключе должен быть целым числом.")); return; }
        const std::string first = ToUtf8(text.left(firstSeparator).trimmed());
        const std::string last = ToUtf8(text.mid(firstSeparator + 1, secondSeparator - firstSeparator - 1).trimmed());
        found = search_->FindComposite(CompositeKey(first, last, year), algorithm);
    }
    ShowResults(found);
}

void MainWindow::RunRangeSearch() {
    if (fieldCombo_->currentIndex() != 2) {
        QMessageBox::information(this, QStringLiteral("Поиск по диапазону"),
            QStringLiteral("Диапазон реализован для атрибута 'Год рождения'. Выберите это поле."));
        return;
    }
    ShowResults(search_->FindYearRange(yearFrom_->value(), yearTo_->value(), CurrentAlgorithm()));
}

void MainWindow::AddPerson() {
    bool ok = false;
    const int id = QInputDialog::getInt(this, QStringLiteral("Новая запись"), QStringLiteral("ID:"), 1, -2147483647, 2147483647, 1, &ok);
    if (!ok) return;
    const QString first = QInputDialog::getText(this, QStringLiteral("Новая запись"), QStringLiteral("Имя:"), QLineEdit::Normal, QString(), &ok);
    if (!ok) return;
    const QString last = QInputDialog::getText(this, QStringLiteral("Новая запись"), QStringLiteral("Фамилия:"), QLineEdit::Normal, QString(), &ok);
    if (!ok) return;
    const int year = QInputDialog::getInt(this, QStringLiteral("Новая запись"), QStringLiteral("Год рождения:"), 2000, 0, 3000, 1, &ok);
    if (!ok) return;
    people_.Add(Person(id, ToUtf8(first), ToUtf8(last), year));
    RebuildSearch();
    RefreshPeopleTable();
}

void MainWindow::RemoveSelectedPerson() {
    const int row = peopleTable_->currentRow();
    if (row < 0 || static_cast<std::size_t>(row) >= people_.GetSize()) {
        QMessageBox::information(this, QStringLiteral("Удаление"), QStringLiteral("Сначала выберите строку в исходной таблице."));
        return;
    }
    people_.RemoveAt(static_cast<std::size_t>(row));
    RebuildSearch();
    RefreshPeopleTable();
    resultsTable_->setRowCount(0);
}

void MainWindow::LoadCsv() {
    const QString path = QFileDialog::getOpenFileName(this, QStringLiteral("Открыть CSV"), QString(), QStringLiteral("CSV (*.csv);;Все файлы (*.*)"));
    if (path.isEmpty()) return;
    std::string error;
    if (!CsvIO::LoadPeople(ToUtf8(path), people_, error)) {
        QMessageBox::critical(this, QStringLiteral("Ошибка импорта"), FromUtf8(error));
        return;
    }
    RebuildSearch();
    RefreshPeopleTable();
    resultsTable_->setRowCount(0);
}

void MainWindow::SaveCsv() {
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить Person в CSV"), QStringLiteral("people.csv"), QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty()) return;
    std::string error;
    if (!CsvIO::SavePeople(ToUtf8(path), people_, error)) QMessageBox::critical(this, QStringLiteral("Ошибка экспорта"), FromUtf8(error));
    else statusBar()->showMessage(QStringLiteral("CSV успешно сохранён"), 5000);
}

void MainWindow::RunBenchmark() {
    setEnabled(false);
    statusBar()->showMessage(QStringLiteral("Выполняется сравнение алгоритмов..."));
    lastBenchmark_ = BenchmarkRunner::RunAll(2000);
    benchmarkTable_->setRowCount(static_cast<int>(lastBenchmark_.GetSize()));
    for (std::size_t i = 0; i < lastBenchmark_.GetSize(); ++i) {
        const BenchmarkResult& row = lastBenchmark_[i];
        const int index = static_cast<int>(i);
        benchmarkTable_->setItem(index, 0, new QTableWidgetItem(QString::fromStdString(row.inputOrder)));
        benchmarkTable_->setItem(index, 1, new QTableWidgetItem(QString::number(static_cast<qulonglong>(row.elementCount))));
        benchmarkTable_->setItem(index, 2, new QTableWidgetItem(QString::number(row.treeBuildMilliseconds, 'f', 3)));
        benchmarkTable_->setItem(index, 3, new QTableWidgetItem(QString::number(row.treeBalanceMilliseconds, 'f', 3)));
        benchmarkTable_->setItem(index, 4, new QTableWidgetItem(QString::number(row.sortedSequenceBuildMilliseconds, 'f', 3)));
        benchmarkTable_->setItem(index, 5, new QTableWidgetItem(QString::number(row.treeSearchMilliseconds, 'f', 3)));
        benchmarkTable_->setItem(index, 6, new QTableWidgetItem(QString::number(row.balancedTreeSearchMilliseconds, 'f', 3)));
        benchmarkTable_->setItem(index, 7, new QTableWidgetItem(QString::number(row.binarySearchMilliseconds, 'f', 3)));
        benchmarkTable_->setItem(index, 8, new QTableWidgetItem(QString::number(static_cast<qulonglong>(row.treeHeight))));
        benchmarkTable_->setItem(index, 9, new QTableWidgetItem(QString::number(static_cast<qulonglong>(row.balancedTreeHeight))));
    }
    setEnabled(true);
    statusBar()->showMessage(QStringLiteral("Бенчмарк завершён: 9 комбинаций размера и порядка входных данных"), 7000);
}

void MainWindow::SaveBenchmarkCsv() {
    if (lastBenchmark_.IsEmpty()) { QMessageBox::information(this, QStringLiteral("Бенчмарк"), QStringLiteral("Сначала запустите сравнение алгоритмов.")); return; }
    const QString path = QFileDialog::getSaveFileName(this, QStringLiteral("Сохранить результаты"), QStringLiteral("benchmark.csv"), QStringLiteral("CSV (*.csv)"));
    if (path.isEmpty()) return;
    std::string error;
    if (!CsvIO::SaveBenchmark(ToUtf8(path), lastBenchmark_, error)) QMessageBox::critical(this, QStringLiteral("Ошибка экспорта"), FromUtf8(error));
    else statusBar()->showMessage(QStringLiteral("Результаты бенчмарка сохранены в CSV"), 5000);
}
