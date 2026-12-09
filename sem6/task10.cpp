#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

struct TrajectoryPoint {
    double time;
    double velocity;
    double altitude;
    double distance;
    double fuel;
};

class Trajectory {
    vector<TrajectoryPoint> points;
    double totalTime;
    double totalFuel;
    double avgVelocity;

public:
    void addPoint(double time, double velocity, double altitude, double distance, double fuel) {
        points.push_back({time, velocity, altitude, distance, fuel});
    }

    bool saveToCSV(const string& filename) {
        ofstream fout(filename);
        if (!fout.is_open()) return false;

        fout << "time,velocity,altitude,distance,fuel\n";
        for (const auto& p : points) {
            fout << p.time << "," << p.velocity << "," << p.altitude << "," << p.distance << "," << p.fuel << "\n";
        }
        fout.close();
        return true;
    }

    void saveReport(const string& filename) {
        ofstream fout(filename);
        fout << "Total flight time: " << totalTime << " s\n";
        fout << "Total fuel consumed: " << totalFuel << " kg\n";
        fout << "Average velocity: " << avgVelocity << " m/s\n";
        fout.close();
    }

    void calculateStats() {
        if (points.empty()) return;
        totalTime = points.back().time;
        totalFuel = points.back().fuel;
        double sum = 0;
        for (const auto& p : points) sum += p.velocity;
        avgVelocity = sum / points.size();
    }
};

int main() {
    Trajectory traj;

    int n;
    cout << "Введите количество точек траектории: ";
    cin >> n;

    for (int i = 0; i < n; i++) {
        double time, velocity, altitude, distance, fuel;
        cout << "time, velocity, altitude, distance, fuel: ";
        cin >> time >> velocity >> altitude >> distance >> fuel;
        traj.addPoint(time, velocity, altitude, distance, fuel);
    }

    traj.calculateStats();

    string csvFile, reportFile;
    cout << "Введите имя CSV файла: ";
    cin >> csvFile;
    cout << "Введите имя файла отчета: ";
    cin >> reportFile;

    traj.saveToCSV(csvFile);
    traj.saveReport(reportFile);

    cout << "Данные сохранены\n";

    return 0;
}
