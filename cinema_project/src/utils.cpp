#include "utils.h"

#include <ctime>
#include <fstream>
#include <sstream>
#include <stdexcept>

using namespace std;

string readFile(const string &path) {
    ifstream file(path, ios::binary);
    if (!file) {
        throw runtime_error("Не удалось открыть файл: " + path);
    }

    ostringstream text;
    text << file.rdbuf();
    return text.str();
}

string readTemplate(const string &name) {
    return readFile("templates/" + name);
}

// В HTML-файле есть, например, {{TITLE}}. Заменяем его нужным текстом.
void setValue(string &html, const string &name, const string &value) {
    string placeholder = "{{" + name + "}}";
    size_t position = 0;

    while (true) {
        position = html.find(placeholder, position);
        if (position == string::npos) {
            break;
        }

        html.replace(position, placeholder.size(), value);
        position += value.size();
    }
}

// Имя посетителя должно оставаться текстом, даже если в нём есть < или >.
string escapeHtml(const string &text) {
    string result;

    for (char symbol : text) {
        switch (symbol) {
        case '&':
            result += "&amp;";
            break;
        case '<':
            result += "&lt;";
            break;
        case '>':
            result += "&gt;";
            break;
        case '"':
            result += "&quot;";
            break;
        case '\'':
            result += "&#39;";
            break;
        // Фигурные скобки не должны превращаться в переменные шаблона.
        case '{':
            result += "&#123;";
            break;
        case '}':
            result += "&#125;";
            break;
        default:
            result += symbol;
            break;
        }
    }

    return result;
}

// Браузер заменяет пробел на +, а некоторые символы — на %XX.
static string decodeUrl(const string &text) {
    string result;

    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == '+') {
            result += ' ';
        } else if (text[i] == '%' && i + 2 < text.size()) {
            string hex = text.substr(i + 1, 2);
            if (hex.find_first_not_of("0123456789abcdefABCDEF") == string::npos) {
                result += static_cast<char>(stoi(hex, nullptr, 16));
                i += 2;
            } else {
                result += text[i];
            }
        } else {
            result += text[i];
        }
    }

    return result;
}

Form parseForm(const string &text) {
    Form form;
    istringstream input(text);
    string part;

    // Пример строки: movie=0&seat=1&seat=25&name=Анна.
    while (getline(input, part, '&')) {
        size_t separator = part.find('=');
        if (separator == string::npos) {
            continue;
        }

        FormField field;
        field.name = decodeUrl(part.substr(0, separator));
        field.value = decodeUrl(part.substr(separator + 1));
        form.fields.push_back(field);
    }

    return form;
}

string getField(const Form &form, const string &name, const string &defaultValue) {
    for (const FormField &field : form.fields) {
        if (field.name == name) {
            return field.value;
        }
    }

    return defaultValue;
}

int getNumber(const Form &form, const string &name, int defaultValue) {
    string text = getField(form, name);
    if (text.empty()) {
        return defaultValue;
    }

    size_t usedCharacters = 0;
    int number = stoi(text, &usedCharacters);

    if (usedCharacters != text.size()) {
        throw invalid_argument("В числовом поле есть лишние символы.");
    }

    return number;
}

bool containsNumber(const vector<int> &numbers, int number) {
    for (int current : numbers) {
        if (current == number) {
            return true;
        }
    }
    return false;
}

vector<int> getSelectedSeats(const Form &form) {
    vector<int> seats;

    for (const FormField &field : form.fields) {
        if (field.name != "seat") {
            continue;
        }

        Form oneField;
        oneField.fields.push_back(field);
        int seat = getNumber(oneField, "seat");

        if (seat < 1 || seat > 48) {
            throw invalid_argument("Неверный номер места.");
        }

        // Одно и то же место не добавляем дважды.
        if (!containsNumber(seats, seat)) {
            seats.push_back(seat);
        }
    }

    if (seats.size() > 6) {
        throw invalid_argument("Можно выбрать не более шести мест.");
    }

    return seats;
}

bool validName(const string &name) {
    if (name.empty() || name.size() > 240) {
        return false;
    }

    bool hasVisibleCharacter = false;
    for (unsigned char symbol : name) {
        if (symbol < 32) {
            return false;
        }
        if (symbol != ' ') {
            hasVisibleCharacter = true;
        }
    }
    return hasVisibleCharacter;
}

vector<string> getDates() {
    time_t now = time(nullptr);
    tm today = *localtime(&now);
    vector<string> dates;

    for (int offset = 0; offset < 7; offset++) {
        tm date = today;
        date.tm_hour = 12;
        date.tm_min = 0;
        date.tm_sec = 0;
        date.tm_mday += offset;
        date.tm_isdst = -1;

        // mktime сам исправляет переход к следующему месяцу или году.
        mktime(&date);
        char buffer[11];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d", &date);
        dates.push_back(buffer);
    }

    return dates;
}

bool validDate(const string &date) {
    vector<string> dates = getDates();
    for (const string &availableDate : dates) {
        if (availableDate == date) {
            return true;
        }
    }
    return false;
}

int getDayNumber(const string &date) {
    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));

    if (year < 1 || month < 1 || month > 12 || day < 1 || day > 31) {
        throw invalid_argument("Неверная дата.");
    }

    // Сколько дней прошло до начала каждого месяца невисокосного года.
    const int daysBeforeMonth[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};

    int fullYears = year - 1;
    int result = fullYears * 365;
    result += fullYears / 4 - fullYears / 100 + fullYears / 400;
    result += daysBeforeMonth[month - 1] + day;

    bool leapYear = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (month > 2 && leapYear) {
        result++;
    }

    return result;
}

string dateLabel(const string &date) {
    return date.substr(8, 2) + "." + date.substr(5, 2);
}

string timeLabel(int minute) {
    int hours = minute / 60;
    int minutes = minute % 60;
    string result;

    if (hours < 10) {
        result += "0";
    }
    result += to_string(hours) + ":";

    if (minutes < 10) {
        result += "0";
    }
    result += to_string(minutes);

    return result;
}

bool isNight(int minute) {
    return minute < 6 * 60 || minute >= 22 * 60;
}
