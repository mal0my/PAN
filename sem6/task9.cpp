#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

struct AtmosphereData {
    double altitude;
    double density;
    double pressure;
};

class Aircraft {
    double mass;
    double wing_area;
    double Cx, Cy;
    double max_thrust;
    double specific_consumption;

public:
    bool loadFromFile(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) return false;

        string line;
        while (getline(fin, line)) {
            size_t pos = line.find('=');
            if (pos != string::npos) {
                string key = line.substr(0, pos);
                double value = stod(line.substr(pos + 1));

                if (key == "mass") mass = value;
                else if (key == "wing_area") wing_area = value;
                else if (key == "Cx") Cx = value;
                else if (key == "Cy") Cy = value;
                else if (key == "max_thrust") max_thrust = value;
                else if (key == "specific_consumption") specific_consumption = value;
            }
        }
        fin.close();
        return true;
    }

    void printParams() {
        cout << "Масса: " << mass << " кг\n";
        cout << "Площадь крыла: " << wing_area << " м²\n";
        cout << "Cx: " << Cx << ", Cy: " << Cy << "\n";
        cout << "Тяга: " << max_thrust << " Н\n";
        cout << "Удельный расход: " << specific_consumption << "\n";
    }
};

class Environment {
    vector<AtmosphereData> table;

public:
    bool loadAtmosphereTable(const string& filename) {
        ifstream fin(filename);
        if (!fin.is_open()) return false;

        string line;
        getline(fin, line); // заголовок
        while (getline(fin, line)) {
            AtmosphereData data;
            char comma;
            fin >> data.altitude >> comma >> data.density >> comma >> data.pressure;
            table.push_back(data);
        }
        fin.close();
        return true;
    }

    double getDensity(double altitude) {
        if (table.empty()) return 1.225;
        if (altitude <= table.front().altitude) return table.front().density;
        if (altitude >= table.back().altitude) return table.back().density;

        for (size_t i = 1; i < table.size(); i++) {
            if (altitude <= table[i].altitude) {
                double t = (altitude - table[i - 1].altitude) / (table[i].altitude - table[i - 1].altitude);
                return table[i - 1].density + t * (table[i].density - table[i - 1].density);
            }
        }
        return table.back().density;
    }
};

int main() {
    Aircraft ac;
    Environment env;

    string aircraftFile, atmosphereFile;
    cout << "Введите имя файла параметров самолета: ";
    cin >> aircraftFile;
    cout << "Введите имя файла атмосферы: ";
    cin >> atmosphereFile;

    if (ac.loadFromFile(aircraftFile)) {
        ac.printParams();
    } else {
        cout << "Ошибка загрузки параметров самолета\n";
    }

    if (env.loadAtmosphereTable(atmosphereFile)) {
        double altitude;
        cout << "Введите высоту для получения плотности: ";
        cin >> altitude;
        cout << "Плотность на высоте " << altitude << " м: " << env.getDensity(altitude) << " кг/м³\n";
    } else {
        cout << "Ошибка загрузки таблицы атмосферы\n";
    }

    return 0;
}
