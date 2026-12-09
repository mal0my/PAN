#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <string>

using namespace std;

struct Point {
    double x, y, z, speed, time;
};

class TrajectoryLogger {
    vector<Point> points;
    string filename;

public:
    TrajectoryLogger(const string& fname) {
        filename = fname;
    }

    void addPoint(double x, double y, double z, double speed, double time) {
        points.push_back({x, y, z, speed, time});
    }

    bool saveToCSV() {
        ofstream fout(filename);
        if (!fout.is_open()) return false;

        fout << "time,x,y,z,speed\n";
        for (const auto& p : points) {
            fout << p.time << "," << p.x << "," << p.y << "," << p.z << "," << p.speed << "\n";
        }
        fout.close();
        return true;
    }

    double calculateTotalDistance() {
        double total = 0;
        for (size_t i = 1; i < points.size(); i++) {
            double dx = points[i].x - points[i - 1].x;
            double dy = points[i].y - points[i - 1].y;
            double dz = points[i].z - points[i - 1].z;
            total += sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }

    double findMaxSpeed() {
        double maxS = 0;
        for (const auto& p : points) {
            if (p.speed > maxS) maxS = p.speed;
        }
        return maxS;
    }

    void printStatistics() {
        cout << "Точек: " << points.size() << "\n";
        cout << "Общее расстояние: " << calculateTotalDistance() << " м\n";
        cout << "Максимальная скорость: " << findMaxSpeed() << " м/с\n";
    }
};

int main() {
    TrajectoryLogger logger("trajectory.csv");

    int n;
    cout << "Введите количество точек: ";
    cin >> n;

    for (int i = 0; i < n; i++) {
        double x, y, z, speed, time;
        cout << "Точка " << (i + 1) << " - x, y, z, speed, time: ";
        cin >> x >> y >> z >> speed >> time;
        logger.addPoint(x, y, z, speed, time);
    }

    logger.saveToCSV();
    logger.printStatistics();

    return 0;
}
