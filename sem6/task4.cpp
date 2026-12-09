#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cmath>

using namespace std;

struct Waypoint {
    int id;
    double x, y, z, speed;
    string desc;
};

class WaypointManager {
    vector<Waypoint> waypoints;
    int currentIndex;
    string filename;

public:
    WaypointManager(const string& fname) {
        filename = fname;
        currentIndex = 0;
    }

    void addWaypoint(int id, double x, double y, double z, double speed, const string& desc) {
        waypoints.push_back({id, x, y, z, speed, desc});
    }

    bool saveRoute() {
        ofstream fout(filename);
        if (!fout.is_open()) return false;
        for (const auto& w : waypoints) {
            fout << w.id << "," << w.x << "," << w.y << "," << w.z << "," << w.speed << "," << w.desc << "\n";
        }
        fout.close();
        return true;
    }

    bool loadRoute() {
        ifstream fin(filename);
        if (!fin.is_open()) return false;
        string line;
        while (getline(fin, line)) {
            Waypoint w;
            char comma;
            fin >> w.id >> comma >> w.x >> comma >> w.y >> comma >> w.z >> comma >> w.speed >> comma >> w.desc;
            waypoints.push_back(w);
        }
        fin.close();
        return true;
    }

    double calculateTotalDistance() {
        double total = 0;
        for (size_t i = 1; i < waypoints.size(); i++) {
            double dx = waypoints[i].x - waypoints[i - 1].x;
            double dy = waypoints[i].y - waypoints[i - 1].y;
            double dz = waypoints[i].z - waypoints[i - 1].z;
            total += sqrt(dx * dx + dy * dy + dz * dz);
        }
        return total;
    }

    Waypoint getNextWaypoint() {
        if (currentIndex < waypoints.size()) {
            return waypoints[currentIndex++];
        }
        return waypoints.back();
    }

    bool checkWaypointReached(double x, double y, double z) {
        if (currentIndex > 0) {
            Waypoint w = waypoints[currentIndex - 1];
            double dx = x - w.x;
            double dy = y - w.y;
            double dz = z - w.z;
            return sqrt(dx * dx + dy * dy + dz * dz) < 10.0;
        }
        return false;
    }

    void printRoute() {
        cout << "Маршрут загружен: " << waypoints.size() << " точек\n";
        cout << "Общее расстояние: " << calculateTotalDistance() << " метров\n";
        if (!waypoints.empty()) {
            cout << "Текущая точка: " << waypoints[0].desc << "(" << waypoints[0].x << ", " << waypoints[0].y << ", " << waypoints[0].z << ")\n";
            if (waypoints.size() > 1) {
                cout << "Следующая точка: " << waypoints[1].desc << "(" << waypoints[1].x << ", " << waypoints[1].y << ", " << waypoints[1].z << ")\n";
            }
        }
    }
};

int main() {
    WaypointManager manager("waypoints.txt");

    int n;
    cout << "Введите количество точек маршрута: ";
    cin >> n;

    for (int i = 0; i < n; i++) {
        int id;
        double x, y, z, speed;
        string desc;
        cout << "id, x, y, z, speed, desc: ";
        cin >> id >> x >> y >> z >> speed >> desc;
        manager.addWaypoint(id, x, y, z, speed, desc);
    }

    manager.saveRoute();
    manager.printRoute();

    return 0;
}
