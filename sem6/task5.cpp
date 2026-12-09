#include <iostream>
#include <fstream>
#include <vector>
#include <string>

using namespace std;

struct ValidationRule {
    string field;
    double min, max;
};

class DataValidator {
    vector<ValidationRule> rules;
    vector<string> errors;
    int totalChecks;
    int passedChecks;

public:
    DataValidator() {
        totalChecks = 0;
        passedChecks = 0;
    }

    void addValidationRule(const string& field, double min, double max) {
        rules.push_back({field, min, max});
    }

    bool validateCoordinates(double x, double y, double z) {
        totalChecks++;
        bool valid = true;
        for (const auto& rule : rules) {
            if (rule.field == "z" && z > rule.max) {
                errors.push_back("Координаты: ОШИБКА - высота " + to_string(z) + " превышает максимум " + to_string(rule.max));
                valid = false;
            }
        }
        if (valid) passedChecks++;
        return valid;
    }

    bool validateSpeed(double speed) {
        totalChecks++;
        bool valid = true;
        for (const auto& rule : rules) {
            if (rule.field == "speed" && speed > rule.max) {
                errors.push_back("Скорость: ОШИБКА - скорость " + to_string(speed) + " превышает максимум " + to_string(rule.max));
                valid = false;
            }
        }
        if (valid) passedChecks++;
        return valid;
    }

    bool validateAcceleration(double acceleration) {
        totalChecks++;
        bool valid = true;
        for (const auto& rule : rules) {
            if (rule.field == "acceleration" && acceleration > rule.max) {
                errors.push_back("Ускорение: ОШИБКА - ускорение " + to_string(acceleration) + " превышает максимум " + to_string(rule.max));
                valid = false;
            }
        }
        if (valid) passedChecks++;
        return valid;
    }

    void generateValidationReport() {
        ofstream fout("validation_report.txt");
        fout << "Отчет валидации:\n";
        for (const auto& err : errors) {
            fout << err << "\n";
        }
        double score = totalChecks > 0 ? (double)passedChecks / totalChecks * 100 : 0;
        fout << "Общий результат: " << score << "% данных валидны\n";
        fout.close();

        cout << "Отчет валидации:\n";
        for (const auto& err : errors) {
            cout << err << "\n";
        }
        cout << "Общий результат: " << score << "% данных валидны\n";
    }

    double getValidationScore() {
        return totalChecks > 0 ? (double)passedChecks / totalChecks * 100 : 0;
    }
};

int main() {
    DataValidator validator;
    validator.addValidationRule("z", 0, 5000);
    validator.addValidationRule("speed", 0, 300);
    validator.addValidationRule("acceleration", 0, 20);

    double x, y, z, speed, acceleration;
    cout << "Введите x, y, z: ";
    cin >> x >> y >> z;
    cout << "Введите скорость: ";
    cin >> speed;
    cout << "Введите ускорение: ";
    cin >> acceleration;

    validator.validateCoordinates(x, y, z);
    validator.validateSpeed(speed);
    validator.validateAcceleration(acceleration);

    validator.generateValidationReport();

    return 0;
}
