#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <sstream>

using namespace std;

class TelemetryFilter {
private:
    vector<vector<string>> data;

public:
    bool loadFromCSV(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) return false;

        string line;
        getline(fin, line); // пропускаем заголовок
        while (getline(fin, line)) {
            vector<string> row;
            stringstream ss(line);
            string val;
            while (getline(ss, val, ',')) {
                row.push_back(val);
            }
            data.push_back(row);
        }
        fin.close();
        return true;
    }

    void filterData() {
        auto isValidAltitude = [](double alt) { return alt >= 0 && alt <= 20000; };
        auto isValidSpeed = [](double speed) { return speed >= 0 && speed <= 500; };

        vector<vector<string>> filtered;
        for (const auto& row : data) {
            if (row.size() >= 5) {
                double alt = stod(row[1]);
                double speed = stod(row[2]);
                if (isValidAltitude(alt) && isValidSpeed(speed)) {
                    filtered.push_back(row);
                }
            }
        }
        data = filtered;
    }

    bool saveToCSV(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) return false;

        fout << "time,altitude,speed,heading,fuel\n";
        for (const auto& row : data) {
            for (size_t i = 0; i < row.size(); i++) {
                fout << row[i];
                if (i + 1 < row.size()) fout << ",";
            }
            fout << "\n";
        }
        fout.close();
        return true;
    }

    void printFilteredStats() {
        cout << "Осталось записей после фильтрации: " << data.size() << "\n";
    }

    // Добавлен публичный метод для получения размера данных
    size_t getDataSize() const {
        return data.size();
    }
};

int main() {
    TelemetryFilter filter;

    string inputFile, outputFile;
    cout << "Введите имя входного файла: ";
    cin >> inputFile;
    cout << "Введите имя выходного файла: ";
    cin >> outputFile;

    if (filter.loadFromCSV(inputFile)) {
        // Используем публичный метод вместо прямого обращения к data
        cout << "Загружено записей: " << filter.getDataSize() << "\n";
        filter.filterData();
        filter.saveToCSV(outputFile);
        filter.printFilteredStats();
    } else {
        cout << "Ошибка открытия файла\n";
    }

    return 0;
}
