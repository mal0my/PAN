#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>

using namespace std;

struct Target {
    int id;
    string name;
    double x, y, z;
    double priority;
    double distance;
};

class TargetManager {
    vector<Target> targets;
    string filename;

public:
    TargetManager(const string& fname) {
        filename = fname;
    }

    void addTarget(int id, const string& name, double x, double y, double z, double priority, double distance) {
        targets.push_back({id, name, x, y, z, priority, distance});
    }

    bool removeTarget(int target_id) {
        auto it = find_if(targets.begin(), targets.end(), [target_id](const Target& t) {
            return t.id == target_id;
        });
        if (it != targets.end()) {
            targets.erase(it);
            return true;
        }
        return false;
    }

    void saveTargetsToFile() {
        ofstream fout(filename);
        for (const auto& t : targets) {
            fout << t.id << "," << t.name << "," << t.x << "," << t.y << "," << t.z << "," << t.priority << "," << t.distance << "\n";
        }
        fout.close();
    }

    void loadTargetsFromFile() {
        ifstream fin(filename);
        string line;
        while (getline(fin, line)) {
            Target t;
            char comma;
            fin >> t.id >> comma >> t.name >> comma >> t.x >> comma >> t.y >> comma >> t.z >> comma >> t.priority >> comma >> t.distance;
            targets.push_back(t);
        }
        fin.close();
    }

    vector<Target> getHighPriorityTargets(double min_priority) {
        vector<Target> result;
        for (const auto& t : targets) {
            if (t.priority >= min_priority) {
                result.push_back(t);
            }
        }
        return result;
    }

    void sortByDistance() {
        sort(targets.begin(), targets.end(), [](const Target& a, const Target& b) {
            return a.distance < b.distance;
        });
    }

    void printTargets() {
        for (const auto& t : targets) {
            cout << "ID: " << t.id << ", " << t.name << ", Position:(" << t.x << ", " << t.y << ", " << t.z << "), Priority: " << t.priority << ", Distance: " << t.distance << "\n";
        }
    }
};

int main() {
    TargetManager manager("targets.txt");

    int n;
    cout << "Введите количество целей: ";
    cin >> n;

    for (int i = 0; i < n; i++) {
        int id;
        string name;
        double x, y, z, priority, distance;
        cout << "ID, name, x, y, z, priority, distance: ";
        cin >> id >> name >> x >> y >> z >> priority >> distance;
        manager.addTarget(id, name, x, y, z, priority, distance);
    }

    manager.saveTargetsToFile();
    cout << "Цели в системе:\n";
    manager.printTargets();

    return 0;
}
