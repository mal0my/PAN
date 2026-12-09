#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>
#include <numeric>

using namespace std;

class FuelAnalyzer {
    vector<double> time_data;
    vector<double> fuel_data;
    vector<double> rpm_data;

public:
    bool loadData(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) return false;

        string line;
        getline(fin, line); // заголовок
        while (getline(fin, line)) {
            stringstream ss(line);
            string val;
            getline(ss, val, ','); time_data.push_back(stod(val));
            getline(ss, val, ','); fuel_data.push_back(stod(val));
            getline(ss, val, ','); rpm_data.push_back(stod(val));
        }
        fin.close();
        return true;
    }

    void detectAnomalies() {
        double sum = accumulate(fuel_data.begin(), fuel_data.end(), 0.0);
        double avg = sum / fuel_data.size();

        auto isAnomaly = [avg](double consumption) {
            return consumption > avg * 1.5;
        };

        cout << "Аномалии расхода топлива:\n";
        for (size_t i = 0; i < fuel_data.size(); i++) {
            if (isAnomaly(fuel_data[i])) {
                cout << "Время " << time_data[i] << " с: расход " << fuel_data[i] << " (средний: " << avg << ")\n";
            }
        }
    }

    double calculateAverageConsumption() {
        double sum = accumulate(fuel_data.begin(), fuel_data.end(), 0.0);
        return sum / fuel_data.size();
    }

    void generateReport(const string& filename) {
        ofstream fout(filename);
        fout << "Средний расход топлива: " << calculateAverageConsumption() << "\n";
        fout << "Всего записей: " << fuel_data.size() << "\n";
        fout.close();
    }
};

int main() {
    FuelAnalyzer analyzer;

    string inputFile, outputFile;
    cout << "Введите имя входного файла: ";
    cin >> inputFile;
    cout << "Введите имя файла отчета: ";
    cin >> outputFile;

    if (analyzer.loadData(inputFile)) {
        cout << "Средний расход: " << analyzer.calculateAverageConsumption() << "\n";
        analyzer.detectAnomalies();
        analyzer.generateReport(outputFile);
    } else {
        cout << "Ошибка открытия файла\n";
    }

    return 0;
}
