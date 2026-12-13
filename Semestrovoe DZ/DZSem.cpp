#define _USE_MATH_DEFINES
#include <iostream>
#include <vector>
#include <cmath>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <string>
#include <algorithm>
#include <numeric>
#include <memory>
#include <cstdlib>
#include <cstdio>

#ifdef _WIN32
#include <direct.h>
#define getcwd _getcwd
#else
#include <unistd.h>
#endif

using namespace std;

// ============================================================================
// КОНСТАНТЫ ВАРИАНТА 8 (Як-40)
// ============================================================================
const double PI = 3.14159265358979;
const double DEG_TO_RAD = PI / 180.0;
const double RAD_TO_DEG = 180.0 / PI;

const double MASS0 = 13900.0;
const double S_WING = 70.0;
const int ENGINE_COUNT = 3;
const double P_ENGINE_NOM_KGS = 1500.0;

const double H_START = 400.0;
const double H_FINISH = 6100.0;
const double V_START = 260.0 / 3.6;
const double V_FINISH = 860.0 / 3.6;

const double MAX_THETA = 15.0 * DEG_TO_RAD;
const double MAX_VY = 10.0;
const double PHI_P = 0.0;

enum OptimizationCriterion { MIN_TIME, MIN_FUEL };

// ============================================================================
// КЛАСС: Atmosphere — ГОСТ 4401-81
// ============================================================================
class Atmosphere
{
private:
    vector<pair<double,double>> rhoTable;
    vector<pair<double,double>> aTable;
    vector<pair<double,double>> gTable;

    double interp(double H, const vector<pair<double,double>>& tab) const
    {
        if (H <= tab.front().first)  return tab.front().second;
        if (H >= tab.back().first)   return tab.back().second;
        for (size_t i = 0; i < tab.size() - 1; i++)
        {
            if (H >= tab[i].first && H <= tab[i+1].first)
            {
                double t = (H - tab[i].first) / (tab[i+1].first - tab[i].first);
                return tab[i].second + t * (tab[i+1].second - tab[i].second);
            }
        }
        return tab.front().second;
    }

public:
    Atmosphere()
    {
        vector<double> alt = {0, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 8000, 10000};
        vector<double> rho = {1.22500, 1.11166, 1.00655, 0.909254, 0.819347,
                              0.736429, 0.660111, 0.590018, 0.526783, 0.413510};
        vector<double> a   = {340.294, 336.435, 332.532, 328.584, 324.589,
                            320.545, 316.452, 312.306, 308.105, 299.532};
        vector<double> g   = {9.8066, 9.8036, 9.8005, 9.7974, 9.7943,
                            9.7912, 9.7882, 9.7851, 9.7820, 9.7759};

        for (size_t i = 0; i < alt.size(); i++)
        {
            rhoTable.push_back({alt[i], rho[i]});
            aTable.push_back({alt[i], a[i]});
            gTable.push_back({alt[i], g[i]});
        }
    }

    double getDensity(double H) const    { return interp(H, rhoTable); }
    double getSoundSpeed(double H) const { return interp(H, aTable); }
    double getGravity(double H) const    { return interp(H, gTable); }
    double getMach(double V, double H) const { return V / getSoundSpeed(H); }
};

// ============================================================================
// КЛАСС: FlightEnvelope — границы полётной области
// ============================================================================
class FlightEnvelope
{
private:
    vector<double> alt, vMin, vMax;

    double interp(double H, const vector<double>& tab) const
    {
        if (H <= alt.front()) return tab.front();
        if (H >= alt.back())  return tab.back();
        for (size_t i = 0; i < alt.size() - 1; i++)
        {
            if (H >= alt[i] && H <= alt[i+1])
            {
                double t = (H - alt[i]) / (alt[i+1] - alt[i]);
                return tab[i] + t * (tab[i+1] - tab[i]);
            }
        }
        return tab.front();
    }

public:
    FlightEnvelope()
    {
        alt  = {0, 1000, 2000, 3000, 4000, 5000, 6000, 7000, 7500};
        vMin = {200, 210, 225, 260, 310, 370, 430, 470, 490};
        vMax = {500, 580, 680, 760, 820, 860, 880, 830, 700};
        for (size_t i = 0; i < vMin.size(); i++) { vMin[i] /= 3.6; vMax[i] /= 3.6; }
    }

    double getVMin(double H) const { return interp(H, vMin); }
    double getVMax(double H) const { return interp(H, vMax); }
    double getHMax() const { return 7500.0; }

    bool isInside(double H, double V) const
    {
        if (H < 0 || H > getHMax()) return false;
        return (V >= getVMin(H) && V <= getVMax(H));
    }
};

// ============================================================================
// КЛАСС: Engine — абстрактный базовый (полиморфизм, семинар 5/6)
// ============================================================================
class Engine
{
public:
    virtual ~Engine() {}
    virtual double getThrust_kgs(double H, double V, int mode) const = 0;
    virtual double getCp_kg_kgs_h(double H, int mode) const = 0;
    virtual int getMaxMode() const = 0;
    virtual int getMinMode() const = 0;
    virtual string getName() const = 0;
};

// ============================================================================
// КЛАСС: EngineAI25 — модель АИ-25 (таблица 40-11)
// ============================================================================
class EngineAI25 : public Engine
{
private:
    struct ModeData {
        int num;
        double P_H0, P_H6;
        double Cp_H0, Cp_H6;
    };
    vector<ModeData> modes;

public:
    EngineAI25()
    {
        modes = {
            {1, 1500.0, 720.0, 0.585, 0.816},
            {2, 1110.0, 530.0, 0.560, 0.781},
            {3,  940.0, 443.0, 0.562, 0.797},
            {4,  770.0, 356.0, 0.578, 0.837},
            {5,  655.0, 297.0, 0.582, 0.879},
            {6,  400.0, 157.0, 0.660, 1.108}
        };
        cout << "Создан двигатель АИ-25: 3 x 1500 кгс, 6 режимов\n";
    }

    ~EngineAI25() override { cout << "Двигатель АИ-25 удалён\n"; }

    int getMaxMode() const override { return 6; }
    int getMinMode() const override { return 1; }
    string getName() const override { return "АИ-25"; }

    double getThrust_kgs(double H, double V, int mode) const override
    {
        if (mode < 1 || mode > 6) return 0.0;
        const ModeData& md = modes[mode - 1];
        double H_km = H / 1000.0;
        double V_kmh = V * 3.6;

        double spdF_at_550 = 0.7;
        double altF_at_6000 = md.P_H6 / (md.P_H0 * spdF_at_550);
        double altF = 1.0 - (1.0 - altF_at_6000) * min(1.0, H_km / 6.0);

        double x = min(1.0, V_kmh / 550.0);
        double spdF = 1.0 - 0.2 * x - 0.1 * x * x;

        return md.P_H0 * ENGINE_COUNT * altF * spdF;
    }

    double getCp_kg_kgs_h(double H, int mode) const override
    {
        if (mode < 1 || mode > 6) return 1.0;
        const ModeData& md = modes[mode - 1];
        double H_km = H / 1000.0;
        return md.Cp_H0 + (md.Cp_H6 - md.Cp_H0) * min(1.0, H_km / 6.0);
    }
};

// ============================================================================
// КЛАСС: Aerodynamics
// ============================================================================
class Aerodynamics
{
private:
    double S, Cx0, K, Cy_alpha, alpha0, Cy_max;

public:
    Aerodynamics(double area)
        : S(area), Cx0(0.025), K(0.042),
        Cy_alpha(4.07), alpha0(-2.0 * DEG_TO_RAD), Cy_max(1.4) {}

    double getWingArea() const { return S; }
    double getCy(double alpha) const { return max(0.0, min(Cy_max, Cy_alpha * (alpha - alpha0))); }
    double getAlphaFromCy(double Cy) const { return Cy / Cy_alpha + alpha0; }

    double getCx(double Cy, double M) const
    {
        return (Cx0 + K * Cy * Cy) * (1.0 + 0.55 * max(0.0, M - 0.2));
    }

    double getDrag_N(double V, double H, double alpha, const Atmosphere& atm) const
    {
        double q = 0.5 * atm.getDensity(H) * V * V;
        return getCx(getCy(alpha), atm.getMach(V, H)) * q * S;
    }
};

// ============================================================================
// КЛАСС: TrajectoryPoint
// ============================================================================
class TrajectoryPoint
{
public:
    double t, H, V, M, alpha, theta, mass, fuelSum, distance;

    TrajectoryPoint(double t_ = 0, double H_ = 0, double V_ = 0, double M_ = 0,
                    double a_ = 0, double th_ = 0, double m_ = MASS0,
                    double f_ = 0, double d_ = 0)
        : t(t_), H(H_), V(V_), M(M_), alpha(a_), theta(th_),
        mass(m_), fuelSum(f_), distance(d_) {}
};

// ============================================================================
// КЛАСС: FlightLogger — RAII-логгер (семинар 6: ios::app, good())
// ============================================================================
class FlightLogger
{
private:
    ofstream fout;

public:
    FlightLogger(const string& filename)
    {
        fout.open(filename, ios::out | ios::app);
        if (!fout.is_open()) { cerr << "Ошибка открытия " << filename << "\n"; return; }
        if (fout.tellp() == 0)
            fout << "time_s,altitude_m,velocity_kmh,mach,alpha_deg,theta_deg,mass_kg,fuel_kg,distance_m\n";
    }

    void log(const TrajectoryPoint& p)
    {
        if (!fout.good()) { cerr << "Ошибка потока при записи!\n"; return; }
        fout << fixed << setprecision(4)
             << p.t << "," << p.H << "," << p.V * 3.6 << "," << p.M << ","
             << p.alpha * RAD_TO_DEG << "," << p.theta * RAD_TO_DEG << ","
             << p.mass << "," << p.fuelSum << "," << p.distance << "\n";
    }

    ~FlightLogger() { if (fout.is_open()) fout.close(); }
};

// ============================================================================
// УТИЛИТА: автопоиск gnuplot по типичным путям macOS/Linux/Windows
// Решает проблему: Qt Creator не видит PATH из .zshrc/.bashrc
// ============================================================================
static string findGnuplot()
{
#ifdef _WIN32
    const char* paths[] = {
        "C:\\Program Files\\gnuplot\\bin\\gnuplot.exe",
        "C:\\Program Files (x86)\\gnuplot\\bin\\gnuplot.exe",
        "gnuplot"
    };
    const int n = 3;
#else
    const char* paths[] = {
        "/opt/homebrew/bin/gnuplot",   // Apple Silicon (M1/M2/M3)
        "/usr/local/bin/gnuplot",      // Intel Mac / Homebrew
        "/opt/local/bin/gnuplot",      // MacPorts
        "/usr/bin/gnuplot",            // Linux / macOS system
        "gnuplot"                      // PATH
    };
    const int n = 5;
#endif

    for (int i = 0; i < n; i++)
    {
        string test = string("\"") + paths[i] + "\" --version 2>/dev/null 1>/dev/null";
        if (system(test.c_str()) == 0)
            return string(paths[i]);
    }
    return "";
}

// ============================================================================
// КЛАСС: Trajectory
// ============================================================================
class Trajectory
{
private:
    vector<TrajectoryPoint> points;

public:
    Trajectory() {}

    Trajectory(const Trajectory& other) : points(other.points)
    {
        cout << "Создана копия траектории (" << points.size() << " точек)\n";
    }

    void addPoint(const TrajectoryPoint& p) { points.push_back(p); }
    const vector<TrajectoryPoint>& getPoints() const { return points; }
    size_t size() const { return points.size(); }

    double getTotalTime() const { return points.empty() ? 0 : points.back().t; }
    double getTotalFuel() const { return points.empty() ? 0 : points.back().fuelSum; }
    double getFinalMass() const { return points.empty() ? MASS0 : points.back().mass; }
    double getTotalDistance() const { return points.empty() ? 0 : points.back().distance; }

    double getAverageFuelConsumption() const
    {
        double tt = getTotalTime();
        return (tt <= 0.0) ? 0.0 : getTotalFuel() / tt;
    }

    int findAltitudeReachedIndex() const
    {
        auto it = find_if(points.begin(), points.end(),
                          [](const TrajectoryPoint& p) { return p.H >= H_FINISH * 0.99; });
        return (it == points.end()) ? -1 : static_cast<int>(it - points.begin());
    }

    double getMaxAlpha() const
    {
        if (points.empty()) return 0.0;
        auto it = max_element(points.begin(), points.end(),
                              [](const TrajectoryPoint& a, const TrajectoryPoint& b) {
                                  return a.alpha < b.alpha;
                              });
        return it->alpha * RAD_TO_DEG;
    }

    double computeTotalFuelByAccumulate() const
    {
        vector<double> dFuel(points.size());
        vector<double> fuelVec(points.size());
        for (size_t i = 0; i < points.size(); i++) fuelVec[i] = points[i].fuelSum;
        adjacent_difference(fuelVec.begin(), fuelVec.end(), dFuel.begin());
        return accumulate(dFuel.begin(), dFuel.end(), 0.0);
    }

    void integrateDistance()
    {
        if (points.size() < 2) return;

        vector<double> times(points.size());
        for (size_t i = 0; i < points.size(); i++) times[i] = points[i].t;

        vector<double> dtVec(times.size());
        adjacent_difference(times.begin(), times.end(), dtVec.begin());
        dtVec[0] = 0.0;

        vector<double> dL(points.size());
        transform(points.begin(), points.end(), dtVec.begin(), dL.begin(),
                  [](const TrajectoryPoint& p, double dt) {
                      return p.V * cos(p.theta) * dt;
                  });

        vector<double> L(points.size());
        partial_sum(dL.begin(), dL.end(), L.begin());

        for (size_t i = 0; i < points.size(); i++) points[i].distance = L[i];
    }

    void saveToTXT(const string& fname) const
    {
        ofstream f(fname);
        if (!f.is_open()) { cerr << "Ошибка открытия " << fname << "\n"; return; }

        f << "====================================================================\n";
        f << "  ОПТИМАЛЬНАЯ ТРАЕКТОРИЯ ЯК-40, ВАРИАНТ 8\n";
        f << "  H: 400 -> 6100 м, V: 260 -> 860 км/ч, 3 x АИ-25\n";
        f << "====================================================================\n\n";
        f << fixed << setprecision(3);
        f << setw(5) << "N" << setw(10) << "t,c" << setw(12) << "H,м"
          << setw(12) << "V,км/ч" << setw(9) << "M" << setw(11) << "a,град"
          << setw(11) << "theta,град" << setw(12) << "m,кг"
          << setw(12) << "G,кг" << setw(12) << "L,м\n";
        f << "--------------------------------------------------------------------\n";

        vector<int> indices(points.size());
        iota(indices.begin(), indices.end(), 1);

        for (size_t i = 0; i < points.size(); i++)
        {
            const auto& p = points[i];
            f << setw(5) << indices[i] << setw(10) << p.t << setw(12) << p.H
              << setw(12) << p.V * 3.6 << setw(9) << p.M
              << setw(11) << p.alpha * RAD_TO_DEG
              << setw(11) << p.theta * RAD_TO_DEG
              << setw(12) << p.mass << setw(12) << p.fuelSum
              << setw(12) << p.distance << "\n";
        }
        f << "--------------------------------------------------------------------\n";
        f << "ИТОГО: время = " << getTotalTime() << " c ("
          << getTotalTime() / 60.0 << " мин)\n";
        f << "Расход топлива = " << getTotalFuel() << " кг\n";
        f << "Дальность L = " << getTotalDistance() << " м ("
          << getTotalDistance() / 1000.0 << " км)\n";
        f << "Конечная масса = " << getFinalMass() << " кг\n";
        f << "Средний расход = " << getAverageFuelConsumption() << " кг/с ("
          << getAverageFuelConsumption() * 3600.0 << " кг/ч)\n";
        f << "Макс. угол атаки = " << getMaxAlpha() << " град\n";
        f.close();
        cout << "Таблица сохранена: " << fname << "\n";
    }

    struct AircraftState {
        double t, H, V, M, alpha, theta, mass, fuelSum, distance;
    };

    void saveToBinary(const string& fname) const
    {
        vector<AircraftState> states(points.size());
        transform(points.begin(), points.end(), states.begin(),
                  [](const TrajectoryPoint& p) {
                      return AircraftState{p.t, p.H, p.V, p.M, p.alpha, p.theta,
                                           p.mass, p.fuelSum, p.distance};
                  });

        ofstream fout(fname, ios::binary);
        if (!fout) { cerr << "Ошибка открытия " << fname << "\n"; return; }
        fout.write(reinterpret_cast<const char*>(states.data()),
                   states.size() * sizeof(AircraftState));
        fout.close();
        cout << "Бинарный файл сохранён: " << fname
             << " (" << states.size() * sizeof(AircraftState) << " байт)\n";
    }

    void analyzeBinary(const string& fname) const
    {
        ifstream fin(fname, ios::binary);
        if (!fin) { cerr << "Ошибка открытия " << fname << "\n"; return; }

        fin.seekg(0, ios::end);
        streamsize size = fin.tellg();
        fin.seekg(0, ios::beg);

        size_t count = size / sizeof(AircraftState);
        vector<AircraftState> states(count);
        fin.read(reinterpret_cast<char*>(states.data()), size);
        if (fin.fail()) { cerr << "Ошибка чтения бинарного файла!\n"; return; }
        fin.close();

        double avgV = accumulate(states.begin(), states.end(), 0.0,
                                 [](double sum, const AircraftState& s) { return sum + s.V; }) / count;

        cout << "Прочитано из бинарного файла: " << count << " состояний, "
             << "средняя V = " << avgV * 3.6 << " км/ч\n";
    }

    void readCSVReport(const string& fname) const
    {
        ifstream fin(fname);
        if (!fin) { cerr << "Ошибка открытия " << fname << "\n"; return; }

        string line;
        getline(fin, line);
        int n = 0;
        double lastH = 0, lastV = 0, lastFuel = 0;
        while (getline(fin, line))
        {
            stringstream ss(line);
            string val;
            vector<double> row;
            while (getline(ss, val, ',')) row.push_back(stod(val));
            if (row.size() >= 9) { lastH = row[1]; lastV = row[2]; lastFuel = row[7]; }
            n++;
        }
        fin.close();
        cout << "CSV-отчёт: " << n << " строк, финальные H=" << lastH
             << " м, V=" << lastV << " км/ч, G=" << lastFuel << " кг\n";
    }

    // === НОВЫЙ МЕТОД: gnuplot с автопоиском ===
    void saveToGnuplot(const string& title, const string& tag) const
    {
        if (points.empty()) return;

        string dataName = "temp_trajectory_" + tag + ".txt";
        string pngName  = "trajectory_" + tag + ".png";
        string gpName   = "plot_trajectory_" + tag + ".gp";

        ofstream tmp(dataName);
        if (!tmp.is_open()) { cerr << "Ошибка " << dataName << "\n"; return; }
        tmp << "# t_s  V_kmh  H_m  alpha_deg  fuel_kg  L_km\n";
        for (const auto& p : points)
        {
            tmp << fixed << setprecision(4)
            << p.t << "\t" << p.V * 3.6 << "\t" << p.H << "\t"
            << p.alpha * RAD_TO_DEG << "\t" << p.fuelSum << "\t"
            << p.distance / 1000.0 << "\n";
        }
        tmp.close();

        ofstream gp(gpName);
        if (!gp.is_open()) { cerr << "Ошибка " << gpName << "\n"; return; }

        gp << "set terminal pngcairo size 1200,800 enhanced font 'Arial,11'\n";
        gp << "set output '" << pngName << "'\n";
        gp << "set encoding utf8\n";
        gp << "set multiplot layout 2,2 title '" << title << "'\n\n";

        gp << "set title 'Траектория H(V)'\n";
        gp << "set xlabel 'V, км/ч'\n";
        gp << "set ylabel 'H, м'\n";
        gp << "set grid\n";
        gp << "plot '" << dataName << "' using 2:3 with linespoints lw 2 pt 7 ps 1.2 lc rgb 'blue' title 'optimal'\n\n";

        gp << "set title 'Угол атаки α(t)'\n";
        gp << "set xlabel 't, с'\n";
        gp << "set ylabel 'α, град'\n";
        gp << "set grid\n";
        gp << "plot '" << dataName << "' using 1:4 with lines lw 2 lc rgb 'red' title 'α(t)'\n\n";

        gp << "set title 'Высота H(t)'\n";
        gp << "set xlabel 't, с'\n";
        gp << "set ylabel 'H, м'\n";
        gp << "set grid\n";
        gp << "plot '" << dataName << "' using 1:3 with lines lw 2 lc rgb 'green' title 'H(t)'\n\n";

        gp << "set title 'Расход G(L)'\n";
        gp << "set xlabel 'L, км'\n";
        gp << "set ylabel 'G, кг'\n";
        gp << "set grid\n";
        gp << "plot '" << dataName << "' using 6:5 with lines lw 2 lc rgb 'purple' title 'G(L)'\n\n";

        gp << "unset multiplot\n";
        gp.close();

        // === АВТОПОИСК GNUPLOT ===
        string gnuplotPath = findGnuplot();
        if (gnuplotPath.empty())
        {
            cout << "Gnuplot не найден по известным путям.\n";
            cout << "Файлы созданы: " << gpName << ", " << dataName << "\n";
            cout << "Установите: brew install gnuplot\n";
            cout << "Затем выполните вручную: gnuplot " << gpName << "\n";
            return;
        }

        cout << "Найден gnuplot: " << gnuplotPath << "\n";

        string cmd = "\"" + gnuplotPath + "\" " + gpName;
#ifdef _WIN32
        cmd += " 2>nul";
#else
        cmd += " 2>/dev/null";
#endif
        int rc = system(cmd.c_str());

        if (rc == 0)
        {
            cout << "График построен: " << pngName << "\n";
#ifdef __APPLE__
            system(("open " + pngName).c_str());
#elif defined(_WIN32)
            system(("start " + pngName).c_str());
#else
            system(("xdg-open " + pngName).c_str());
#endif
        }
        else
        {
            cout << "Ошибка запуска gnuplot. Выполните вручную:\n";
            cout << "  " << gnuplotPath << " " << gpName << "\n";
        }
    }
};

// ============================================================================
// КЛАСС: DynamicProgrammingSolver — метод Беллмана
// ============================================================================
class DynamicProgrammingSolver
{
private:
    int NH, NM;
    double dH, dM;
    vector<double> Hg, Mg;
    const Atmosphere& atm;
    const Engine& eng;
    const Aerodynamics& aero;
    const FlightEnvelope& env;
    OptimizationCriterion criterion;

    vector<double> sinThetaValues;

    struct Seg { double t = 0, g = 0; int mode = 2; double st = 0.0; bool ok = false; };

    void initGrid()
    {
        sinThetaValues.clear();
        double maxST = (criterion == MIN_TIME) ? sin(MAX_THETA) : sin(8.0 * DEG_TO_RAD);
        for (int k = 1; k <= 500; k++)
        {
            double st = k * 0.002;
            if (st <= maxST) sinThetaValues.push_back(st);
        }
        sinThetaValues.push_back(maxST);
    }

    Seg razgon(int i, int j, double m) const
    {
        Seg best;
        double H = Hg[i];
        double a = atm.getSoundSpeed(H);
        double V1 = Mg[j] * a, V2 = Mg[j + 1] * a, V = 0.5 * (V1 + V2);

        double gH = atm.getGravity(H);
        double q = 0.5 * atm.getDensity(H) * V * V;
        double al = aero.getAlphaFromCy(m * gH / (q * aero.getWingArea()));
        double X_N = aero.getDrag_N(V, H, al, atm);

        for (int mode = eng.getMinMode(); mode <= eng.getMaxMode(); mode++)
        {
            double P_kgs = eng.getThrust_kgs(H, V, mode);
            double P_N = P_kgs * 9.81;
            double acc = (P_N - X_N) / m;
            if (acc <= 0.05) continue;

            double t = (V2 - V1) / acc;
            double g = P_kgs * eng.getCp_kg_kgs_h(H, mode) * t / 3600.0;

            double cost = (criterion == MIN_TIME) ? t : g;
            double bestCost = (criterion == MIN_TIME) ? best.t : best.g;
            if (!best.ok || cost < bestCost)
            { best.t = t; best.g = g; best.mode = mode; best.st = 0.0; best.ok = true; }
        }
        return best;
    }

    Seg podiem(int i, int j, double m) const
    {
        Seg best;
        double H1 = Hg[i], H2 = Hg[i + 1], H = 0.5 * (H1 + H2);
        double V = Mg[j] * atm.getSoundSpeed(H);

        double gH = atm.getGravity(H);
        double q = 0.5 * atm.getDensity(H) * V * V;
        double al = aero.getAlphaFromCy(m * gH / (q * aero.getWingArea()));
        double X_N = aero.getDrag_N(V, H, al, atm);

        for (int mode = eng.getMinMode(); mode <= eng.getMaxMode(); mode++)
        {
            double P_kgs = eng.getThrust_kgs(H, V, mode);
            double P_N = P_kgs * 9.81;
            double P_ex = P_N - X_N;
            if (P_ex <= 0) continue;

            for (double st : sinThetaValues)
            {
                double sinT = min(st, P_ex / (m * gH));
                if (sinT <= 0.005) continue;
                double Vy = min(V * sinT, MAX_VY);
                double t = (H2 - H1) / Vy;
                double g = P_kgs * eng.getCp_kg_kgs_h(H, mode) * t / 3600.0;

                double cost = (criterion == MIN_TIME) ? t : g;
                double bestCost = (criterion == MIN_TIME) ? best.t : best.g;
                if (!best.ok || cost < bestCost)
                { best.t = t; best.g = g; best.mode = mode; best.st = sinT; best.ok = true; }
            }
        }
        return best;
    }

    Seg komb(int i, int j, double m) const
    {
        Seg best;
        double H1 = Hg[i], H2 = Hg[i + 1], H = 0.5 * (H1 + H2);
        double a = atm.getSoundSpeed(H);
        double V1 = Mg[j] * a, V2 = Mg[j + 1] * a, V = 0.5 * (V1 + V2);

        double gH = atm.getGravity(H);
        double q = 0.5 * atm.getDensity(H) * V * V;
        double al = aero.getAlphaFromCy(m * gH / (q * aero.getWingArea()));
        double X_N = aero.getDrag_N(V, H, al, atm);

        for (int mode = eng.getMinMode(); mode <= eng.getMaxMode(); mode++)
        {
            double P_kgs = eng.getThrust_kgs(H, V, mode);
            double P_N = P_kgs * 9.81;
            double P_ex = P_N - X_N;
            if (P_ex <= 0) continue;

            double acc = P_ex / m;
            double t1 = (V2 - V1) / acc;

            for (double st : sinThetaValues)
            {
                double sinT = min(st, P_ex / (m * gH));
                if (sinT <= 0.005) continue;
                double t2 = (H2 - H1) / min(V * sinT, MAX_VY);
                double t = max(t1, t2);
                double Vy = (H2 - H1) / t;
                if (Vy < 0.3 || Vy > MAX_VY) continue;

                double g = P_kgs * eng.getCp_kg_kgs_h(H, mode) * t / 3600.0;

                double cost = (criterion == MIN_TIME) ? t : g;
                double bestCost = (criterion == MIN_TIME) ? best.t : best.g;
                if (!best.ok || cost < bestCost)
                { best.t = t; best.g = g; best.mode = mode; best.st = sinT; best.ok = true; }
            }
        }
        return best;
    }

public:
    DynamicProgrammingSolver(const Atmosphere& a, const Engine& e,
                             const Aerodynamics& ad, const FlightEnvelope& en,
                             OptimizationCriterion crit)
        : NH(20), NM(15), atm(a), eng(e), aero(ad), env(en), criterion(crit)
    {
        initGrid();
        double M0 = V_START / atm.getSoundSpeed(H_START);
        double M1 = V_FINISH / atm.getSoundSpeed(H_FINISH);
        dH = (H_FINISH - H_START) / NH;
        dM = (M1 - M0) / NM;
        Hg.resize(NH + 1); Mg.resize(NM + 1);
        for (int i = 0; i <= NH; i++) Hg[i] = H_START + i * dH;
        for (int j = 0; j <= NM; j++) Mg[j] = M0 + j * dM;
    }

    Trajectory solve()
    {
        cout << "\n=== ДП: сетка H-M, " << NH + 1 << " x " << NM + 1
             << " узлов, dH=" << dH << " м, dM=" << dM << " ===\n";
        cout << "Критерий: " << (criterion == MIN_TIME ? "МИНИМУМ ВРЕМЕНИ"
                                                       : "МИНИМУМ ТОПЛИВА") << "\n";

        const double INF = 1e100;
        vector<vector<double>> A(NM + 1, vector<double>(NH, INF));
        vector<vector<double>> B(NM, vector<double>(NH + 1, INF));
        vector<vector<double>> C(NM, vector<double>(NH, INF));
        vector<vector<double>> cost(NH + 1, vector<double>(NM + 1, INF));
        vector<vector<double>> tSum(NH + 1, vector<double>(NM + 1, 0));
        vector<vector<double>> fuelSum(NH + 1, vector<double>(NM + 1, 0));
        vector<vector<int>> pi(NH + 1, vector<int>(NM + 1, -1));
        vector<vector<int>> pj(NH + 1, vector<int>(NM + 1, -1));
        vector<vector<Seg>> segInfo(NH + 1, vector<Seg>(NM + 1));

        cost[0][0] = 0.0;

        for (int i = 0; i <= NH; i++)
            for (int j = 0; j <= NM; j++)
            {
                if (cost[i][j] >= INF) continue;
                double m = MASS0 - fuelSum[i][j];

                if (j < NM) {
                    Seg s = razgon(i, j, m);
                    if (s.ok) {
                        double w = (criterion == MIN_TIME) ? s.t : s.g;
                        if (cost[i][j] + w < cost[i][j + 1]) {
                            cost[i][j + 1] = cost[i][j] + w;
                            tSum[i][j + 1] = tSum[i][j] + s.t;
                            fuelSum[i][j + 1] = fuelSum[i][j] + s.g;
                            A[j][i] = s.g;
                            pi[i][j + 1] = i; pj[i][j + 1] = j;
                            segInfo[i][j + 1] = s;
                        }
                    }
                }
                if (i < NH) {
                    Seg s = podiem(i, j, m);
                    if (s.ok) {
                        double w = (criterion == MIN_TIME) ? s.t : s.g;
                        if (cost[i][j] + w < cost[i + 1][j]) {
                            cost[i + 1][j] = cost[i][j] + w;
                            tSum[i + 1][j] = tSum[i][j] + s.t;
                            fuelSum[i + 1][j] = fuelSum[i][j] + s.g;
                            B[j][i] = s.g;
                            pi[i + 1][j] = i; pj[i + 1][j] = j;
                            segInfo[i + 1][j] = s;
                        }
                    }
                }
                if (i < NH && j < NM) {
                    Seg s = komb(i, j, m);
                    if (s.ok) {
                        double w = (criterion == MIN_TIME) ? s.t : s.g;
                        if (cost[i][j] + w < cost[i + 1][j + 1]) {
                            cost[i + 1][j + 1] = cost[i][j] + w;
                            tSum[i + 1][j + 1] = tSum[i][j] + s.t;
                            fuelSum[i + 1][j + 1] = fuelSum[i][j] + s.g;
                            C[j][i] = s.g;
                            pi[i + 1][j + 1] = i; pj[i + 1][j + 1] = j;
                            segInfo[i + 1][j + 1] = s;
                        }
                    }
                }
            }

        int fi = -1, fj = -1;
        double bestDist = INF;

        for (int i = NH; i >= 0; i--)
        {
            for (int j = NM; j >= 0; j--)
            {
                if (cost[i][j] >= INF) continue;
                double dH_norm = (Hg[i] - Hg[NH]) / (Hg[NH] - Hg[0]);
                double dM_norm = (Mg[j] - Mg[NM]) / (Mg[NM] - Mg[0]);
                double dist = dH_norm * dH_norm + dM_norm * dM_norm;
                if (dist < bestDist)
                {
                    bestDist = dist;
                    fi = i;
                    fj = j;
                }
            }
        }

        if (fi < 0 || fj < 0)
        {
            cerr << "ОШИБКА: не удалось найти достижимую точку!\n";
            return Trajectory();
        }

        if (fi < NH || fj < NM)
        {
            cout << "ВНИМАНИЕ: целевая точка недостижима (физический предел).\n";
            cout << "Ближайшая достижимая: H=" << Hg[fi] << " м, V="
                 << Mg[fj] * atm.getSoundSpeed(Hg[fi]) * 3.6 << " км/ч\n";
        }
        else
        {
            cout << "Целевая точка достигнута: H=" << Hg[fi] << " м, V="
                 << Mg[fj] * atm.getSoundSpeed(Hg[fi]) * 3.6 << " км/ч\n";
        }

        vector<pair<int, int>> path;
        int i = fi, j = fj;
        while (i >= 0 && j >= 0)
        {
            path.push_back({i, j});
            if (i == 0 && j == 0) break;
            int oi = pi[i][j], oj = pj[i][j];
            if (oi < 0 || oj < 0)
            {
                cerr << "ОШИБКА: путь прерван на точке (" << i << ", " << j << ")\n";
                return Trajectory();
            }
            i = oi;
            j = oj;
        }
        reverse(path.begin(), path.end());
        cout << "Восстановлен путь из " << path.size() << " точек\n";

        Trajectory traj;
        double t = 0, gsum = 0;
        for (size_t k = 0; k < path.size(); k++)
        {
            int i = path[k].first, j = path[k].second;
            double m = MASS0 - gsum;
            double H = Hg[i], V = Mg[j] * atm.getSoundSpeed(H);
            double gH = atm.getGravity(H);
            double q = 0.5 * atm.getDensity(H) * V * V;
            double al = aero.getAlphaFromCy(m * gH / (q * aero.getWingArea()));
            double th = 0;
            if (k > 0)
            {
                Seg s = segInfo[i][j];
                th = asin(min(max(s.st, 0.0), sin(MAX_THETA)));
            }
            traj.addPoint(TrajectoryPoint(t, H, V, Mg[j], al, th, m, gsum, 0));
            if (k > 0) { t += segInfo[i][j].t; gsum += segInfo[i][j].g; }
        }

        traj.integrateDistance();

        if (traj.size() == 0)
        {
            cerr << "ОШИБКА: траектория не построена!\n";
        }
        else
        {
            cout << "Финальная точка: H=" << traj.getPoints().back().H
                 << " м, V=" << traj.getPoints().back().V * 3.6 << " км/ч\n";
        }

        cout << "ИТОГО (ДП): Время = " << tSum[fi][fj]
             << " c, Топливо = " << fuelSum[fi][fj] << " кг\n";
        return traj;
    }
};

// ============================================================================
// УТИЛИТА: удаление файлов
// ============================================================================
static bool tryRemove(const string& fname)
{
    if (std::remove(fname.c_str()) == 0)
    {
        cout << "  [OK] Удалён: " << fname << "\n";
        return true;
    }
    return false;
}

static void deleteTrajectoryFiles()
{
    cout << "\n=== УДАЛЕНИЕ ФАЙЛОВ ТРАЕКТОРИИ ===\n";

    vector<string> files = {
        "trajectory_min_time.txt", "trajectory_min_fuel.txt",
        "trajectory_min_time.bin", "trajectory_min_fuel.bin",
        "flight_log.csv",
        "temp_trajectory_min_time.txt", "temp_trajectory_min_fuel.txt",
        "plot_trajectory_min_time.gp", "plot_trajectory_min_fuel.gp",
        "trajectory_min_time.png", "trajectory_min_fuel.png",
        "trajectory.png", "plot_trajectory.gp", "temp_trajectory.txt"
    };

    int removed = 0, notFound = 0;
    for (const auto& f : files)
    {
        if (tryRemove(f)) removed++;
        else notFound++;
    }

    cout << "-----------------------------------------------\n";
    cout << "Удалено файлов: " << removed << "\n";
    if (notFound > 0)
        cout << "Не найдено: " << notFound << "\n";
    cout << "===============================================\n";
}

// ============================================================================
// КЛАСС: FlightSystem
// ============================================================================
class FlightSystem
{
private:
    Atmosphere atm;
    FlightEnvelope env;
    unique_ptr<Engine> engine;
    Aerodynamics aero;

public:
    FlightSystem() : aero(S_WING)
    {
        engine = make_unique<EngineAI25>();
    }

    void runOnce(OptimizationCriterion crit)
    {
        EngineAI25* ai25 = dynamic_cast<EngineAI25*>(engine.get());
        if (ai25)
            cout << "Полиморфизм: объект распознан как " << ai25->getName()
                 << ", режимов: " << ai25->getMinMode() << "-" << ai25->getMaxMode() << "\n";

        DynamicProgrammingSolver solver(atm, *engine, aero, env, crit);
        Trajectory traj = solver.solve();

        Trajectory trajCopy = traj;

        string tag = (crit == MIN_TIME) ? "min_time" : "min_fuel";
        string title = (crit == MIN_TIME) ? "Yak-40: min time" : "Yak-40: min fuel";
        traj.saveToTXT("trajectory_" + tag + ".txt");
        traj.saveToBinary("trajectory_" + tag + ".bin");
        traj.analyzeBinary("trajectory_" + tag + ".bin");
        traj.saveToGnuplot(title, tag);

        FlightLogger logger("flight_log.csv");
        for (const auto& p : traj.getPoints()) logger.log(p);
        cout << "Данные добавлены в flight_log.csv\n";

        traj.readCSVReport("flight_log.csv");

        int idx = traj.findAltitudeReachedIndex();
        if (idx >= 0)
            cout << "Целевая высота достигнута на точке " << idx + 1
                 << " (t = " << traj.getPoints()[idx].t << " c)\n";

        cout << "Проверка accumulate: суммарный расход = "
             << traj.computeTotalFuelByAccumulate() << " кг\n";

        cout << "\n=== ИТОГ ===\n";
        cout << "Время маневра: " << traj.getTotalTime() << " c ("
             << traj.getTotalTime() / 60.0 << " мин)\n";
        cout << "Расход топлива: " << traj.getTotalFuel() << " кг\n";
        cout << "Дальность L: " << traj.getTotalDistance() << " м\n";
        cout << "Конечная масса: " << traj.getFinalMass() << " кг\n";
        cout << "Средний расход: " << traj.getAverageFuelConsumption()
             << " кг/с (" << traj.getAverageFuelConsumption() * 3600.0 << " кг/ч)\n";
        cout << "Макс. угол атаки: " << traj.getMaxAlpha() << " град\n";
        cout << "Точек траектории: " << traj.size() << "\n";
    }

    void run()
    {
        char cwd[1024];
        if (getcwd(cwd, sizeof(cwd)) != nullptr)
            cout << "Рабочая папка: " << cwd << "\n";

        cout << "\n=================================================\n";
        cout << "   РАСЧЕТ ОПТИМАЛЬНОЙ ТРАЕКТОРИИ ЯК-40\n";
        cout << "   Вариант 8: H=400->6100 м, V=260->860 км/ч\n";
        cout << "=================================================\n";

        while (true)
        {
            cout << "\n-------------------------------------------------\n";
            cout << "  МЕНЮ:\n";
            cout << "  1 - Минимизация времени полета\n";
            cout << "  2 - Минимизация расхода топлива\n";
            cout << "  9 - Удалить все файлы траектории\n";
            cout << "  0 - Выход из программы\n";
            cout << "-------------------------------------------------\n";
            cout << "Ваш выбор: ";

            int choice = 0;
            if (!(cin >> choice))
            {
                cin.clear();
                cin.ignore(10000, '\n');
                cerr << "Неверный ввод! Попробуйте снова.\n";
                continue;
            }

            switch (choice)
            {
            case 1:
                cout << "\n>>> Запуск: МИНИМУМ ВРЕМЕНИ\n";
                runOnce(MIN_TIME);
                break;
            case 2:
                cout << "\n>>> Запуск: МИНИМУМ ТОПЛИВА\n";
                runOnce(MIN_FUEL);
                break;
            case 9:
                deleteTrajectoryFiles();
                break;
            case 0:
                cout << "\nВыход из программы. До свидания!\n";
                return;
            default:
                cerr << "Неверный выбор! Введите 0, 1, 2 или 9.\n";
                break;
            }
        }
    }
};

// ============================================================================
// ГЛАВНАЯ ФУНКЦИЯ
// ============================================================================
int main()
{
#ifdef _WIN32
    setlocale(LC_ALL, "Russian");
#else
    setlocale(LC_ALL, "");
#endif
    FlightSystem fs;
    fs.run();
    return 0;
}
