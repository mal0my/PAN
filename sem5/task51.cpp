#include <iostream>
#include <iomanip>

using namespace std;

class Engine
{
private:
    double thrust;
    double fuelFlow;
    double fuel;

public:
    Engine(double T, double F, double f)
    {
        thrust = T;
        fuelFlow = F;
        fuel = f;
    }

    double getThrust()
    {
        if (fuel > 0)
            return thrust;
        return 0;
    }

    bool hasFuel()
    {
        return fuel > 0;
    }

    void burn(double dt)
    {
        if (fuel > 0)
        {
            fuel -= fuelFlow * dt;
            if (fuel < 0)
                fuel = 0;
        }
    }
};

class Aerodynamics
{
private:
    double dragCoefficient;
    double airDensity;
    double wingArea;

public:
    Aerodynamics(double Cd, double p, double S)
    {
        dragCoefficient = Cd;
        airDensity = p;
        wingArea = S;
    }

    double computeDrag(double velocity)
    {
        return 0.5 * dragCoefficient * airDensity * wingArea * velocity * velocity;
    }
};

class FlightSystem
{
private:
    Engine engine;
    Aerodynamics aero;
    double altitude;
    double velocity;
    double mass;
    double time;

public:
    FlightSystem(Engine e, Aerodynamics a, double m) : engine(e), aero(a), mass(m)
    {
        altitude = 0;
        velocity = 0;
        time = 0;
    }

    void simulate(double dt, double totalTime)
    {
        const double g = 9.81;

        while (time < totalTime && engine.hasFuel())
        {
            double T = engine.getThrust();
            double D = aero.computeDrag(velocity);
            double a = (T - D) / mass - g;

            velocity += a * dt;
            altitude += velocity * dt;

            cout << fixed << setprecision(2);
            cout << "t=" << time << "с | h=" << altitude << "м | v=" << velocity << "м/с | a=" << a << "м/с² | T=" << T << "Н | D=" << D << "Н\n";

            engine.burn(dt);
            time += dt;
        }

        cout << "--- Полет завершен ---\n";
    }

    void printSummary()
    {
        cout << "Итоговая высота: " << altitude << " м\n";
        cout << "Итоговая скорость: " << velocity << " м/с\n";
    }
};

int main()
{
    double thrust, fuelFlow, fuel;
    cout << "=== Параметры двигателя ===\n";
    cout << "Введите тягу (Н): ";
    cin >> thrust;
    cout << "Введите расход топлива (кг/с): ";
    cin >> fuelFlow;
    cout << "Введите количество топлива (кг): ";
    cin >> fuel;

    double Cd, p, S;
    cout << "\n=== Параметры аэродинамики ===\n";
    cout << "Введите коэффициент сопротивления Cd: ";
    cin >> Cd;
    cout << "Введите плотность воздуха (кг/м³): ";
    cin >> p;
    cout << "Введите площадь крыла (м²): ";
    cin >> S;

    double mass;
    cout << "\n=== Параметры самолета ===\n";
    cout << "Введите массу самолета (кг): ";
    cin >> mass;

    double dt, totalTime;
    cout << "\n=== Параметры симуляции ===\n";
    cout << "Введите шаг времени (с): ";
    cin >> dt;
    cout << "Введите общее время симуляции (с): ";
    cin >> totalTime;

    Engine engine(thrust, fuelFlow, fuel);
    Aerodynamics aero(Cd, p, S);
    FlightSystem flight(engine, aero, mass);

    cout << "\n=== Начало симуляции ===\n";
    flight.simulate(dt, totalTime);
    flight.printSummary();

    return 0;
}
