#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>
#include <cmath>

using namespace std;

class WaypointSorter {
    struct Waypoint {
        int id;
        double x, y, z;
        string name;
        double distance;
    };
    vector<Waypoint> waypoints;

public:
    bool loadWaypoints(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) return false;

        string line;
        while (getline(fin, line)) {
            Waypoint w;
            char comma;
            fin >> w.id >> comma >> w.x >> comma >> w.y >> comma >> w.z >> comma >> w.name;
            waypoints.push_back(w);
        }
        fin.close();
        return true;
    }

    void calculateDistances(double current_x, double current_y, double current_z) {
        for (auto& w : waypoints) {
            double dx = w.x - current_x;
            double dy = w.y - current_y;
            double dz = w.z - current_z;
            w.distance = sqrt(dx * dx + dy * dy + dz * dz);
        }
    }

    void sortByDistance() {
        auto compareByDistance = [](const Waypoint& a, const Waypoint& b) {
            return a.distance < b.distance;
        };
        sort(waypoints.begin(), waypoints.end(), compareByDistance);
    }

    void saveSortedWaypoints(const string& filename) {
        ofstream fout(filename);
        for (const auto& w : waypoints) {
            fout << w.id << "," << w.x << "," << w.y << "," << w.z << "," << w.name << "," << w.distance << "\n";
        }
        fout.close();
    }

    void printWaypoints() {
        for (const auto& w : waypoints) {
            cout << "ID: " << w.id << ", " << w.name << ", расстояние: " << w.distance << " м\n";
        }
    }
};

int main() {
    WaypointSorter sorter;

    string inputFile, outputFile;
    cout << "Введите имя входного файла: ";
    cin >> inputFile;
    cout << "Введите имя выходного файла: ";
    cin >> outputFile;

    double cx, cy, cz;
    cout << "Введите текущую позицию x, y, z: ";
    cin >> cx >> cy >> cz;

    if (sorter.loadWaypoints(inputFile)) {
        sorter.calculateDistances(cx, cy, cz);
        sorter.sortByDistance();
        sorter.saveSortedWaypoints(outputFile);
        sorter.printWaypoints();
    } else {
        cout << "Ошибка открытия файла\n";
    }

    return 0;
}
