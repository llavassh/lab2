#pragma once

#include "DynamicArray.hpp"
#include "Person.hpp"
#include "PersonSearchService.hpp"
#include "Benchmark.hpp"
#include <QMainWindow>
#include <memory>

class QTableWidget;
class QComboBox;
class QLineEdit;
class QSpinBox;
class QLabel;

class MainWindow : public QMainWindow {
private:
    DynamicArray<Person> people_;
    std::unique_ptr<PersonSearchService> search_;
    DynamicArray<BenchmarkResult> lastBenchmark_;

    QTableWidget* peopleTable_;
    QTableWidget* resultsTable_;
    QTableWidget* benchmarkTable_;
    QComboBox* fieldCombo_;
    QComboBox* algorithmCombo_;
    QLineEdit* searchInput_;
    QSpinBox* yearFrom_;
    QSpinBox* yearTo_;
    QLabel* statusLabel_;

    void BuildInterface();
    void LoadSampleData();
    void RebuildSearch();
    void RefreshPeopleTable();
    void ShowResults(const DynamicArray<std::size_t>& positions);
    void RunExactSearch();
    void RunRangeSearch();
    void AddPerson();
    void RemoveSelectedPerson();
    void LoadCsv();
    void SaveCsv();
    void RunBenchmark();
    void SaveBenchmarkCsv();
    SearchAlgorithm CurrentAlgorithm() const;

public:
    explicit MainWindow(QWidget* parent = nullptr);
};
