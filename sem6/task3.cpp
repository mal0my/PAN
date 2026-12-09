#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

struct TelemetryData {
    double time;
    double altitude;
    double speed;
    double heading;
    double fuel;
};

class TelemetryLogger {
private:
    vector<TelemetryData> data;
    string filename;
    int fileCounter;

public:
    TelemetryLogger(const string& fname) {
        filename = fname;
        fileCounter = 1;
    }

    bool logData(double time, double altitude, double speed, double heading, double fuel) {
        data.push_back({time, altitude, speed, heading, fuel});
        return true;
    }

    void rotateFileIfNeeded() {
        if (data.size() >= 100) {
            string newFilename = filename + "_" + to_string(fileCounter++) + ".bin";
            ofstream fout(newFilename, ios::binary);
            fout.write(reinterpret_cast<char*>(data.data()), data.size() * sizeof(TelemetryData));
            fout.close();
            data.clear();
        }
    }

    vector<TelemetryData> readLogFile(const string& fname) {
        vector<TelemetryData> result;
        ifstream fin(fname, ios::binary);
        if (!fin.is_open()) return result;

        fin.seekg(0, ios::end);
        size_t size = fin.tellg();
        fin.seekg(0, ios::beg);

        size_t count = size / sizeof(TelemetryData);
        result.resize(count);
        fin.read(reinterpret_cast<char*>(result.data()), size);
        fin.close();
        return result;
    }

    void printLogSummary() {
        cout << "Всего записей: " << data.size() << "\n";
        if (!data.empty()) {
            cout << "Последняя запись - время: " << data.back().time << ", высота: " << data.back().altitude << "\n";
        }
    }

    // Добавлен публичный метод для сохранения в бинарный файл
    bool saveToBinaryFile(const string& fname) {
        ofstream fout(fname, ios::binary);
        if (!fout.is_open()) return false;

        fout.write(reinterpret_cast<char*>(data.data()), data.size() * sizeof(TelemetryData));
        fout.close();
        return true;
    }

    // Геттер для получения размера данных
    size_t getDataSize() const {
        return data.size();
    }
};

int main() {
    TelemetryLogger logger("telemetry.bin");

    int n;
    cout << "Введите количество записей: ";
    cin >> n;

    for (int i = 0; i < n; i++) {
        double time, altitude, speed, heading, fuel;
        cout << "time, altitude, speed, heading, fuel: ";
        cin >> time >> altitude >> speed >> heading >> fuel;
        logger.logData(time, altitude, speed, heading, fuel);
    }

    logger.printLogSummary();

    // Используем публичный метод вместо прямого обращения к private полю
    logger.saveToBinaryFile("telemetry.bin");

    cout << "Данные сохранены в telemetry.bin\n";

    // Проверка чтения
    vector<TelemetryData> loaded = logger.readLogFile("telemetry.bin");
    cout << "Прочитано записей из файла: " << loaded.size() << "\n";

    return 0;
}
