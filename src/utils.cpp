#include "utils.h"

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace std;

string readFile(const string &path) { // чтение содержимого в строку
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

// в HTML-файле есть, например, {{TITLE}}. Заменяем его нужным текстом.
void setValue(string &html, const string &name, const string &value) {
    string placeholder = "{{" + name + "}}";
    size_t position = html.find(placeholder);
    while (position != string::npos) {
        html.replace(position, placeholder.size(), value);
        // ищем следующую метку после уже подставленного текста.
        position = html.find(placeholder, position + value.size());
    }
}

string getField(const Form &form, const string &name, const string &defaultValue) {
    for (const FormField &field : form.fields) {
        if (field.name == name) {
            return field.value;
        }
    }

    return defaultValue;
}

bool containsNumber(const vector<int> &numbers, int number) { // проверка на наличие числа
    // если число не найдено, find возвращает итератор конца списка.
    return find(numbers.begin(), numbers.end(), number) != numbers.end();
}

vector<string> getDates() { // получает текущую дату, делает семь копий со смещением 
    time_t now = time(nullptr); // от 0 до 6 дней и приводит их к формату год-месяц-день
    tm today = *localtime(&now);
    vector<string> dates;
    // используем полдень, чтобы пересчёт даты не зависел от перехода времени около полуночи.
    today.tm_hour = 12;
    today.tm_min = today.tm_sec = 0;
    today.tm_isdst = -1;

    for (int offset = 0; offset < 7; offset++) {
        tm date = today;
        date.tm_mday += offset;

        // mktime сам исправляет переход к следующему месяцу или году.
        mktime(&date);
        char buffer[11];
        strftime(buffer, sizeof(buffer), "%Y-%m-%d", &date);
        dates.push_back(buffer);
    }

    return dates;
}

bool validDate(const string &date) { //проверяет, входит ли строка даты в полученный список.
    vector<string> dates = getDates();
    return find(dates.begin(), dates.end(), date) != dates.end();
}

int getDayNumber(const string &date) { //разбирает год, месяц и день через substr и считает порядковый номер дня
    int year = stoi(date.substr(0, 4));
    int month = stoi(date.substr(5, 2));
    int day = stoi(date.substr(8, 2));

    if (year < 1 || month < 1 || month > 12 || day < 1 || day > 31) {
        throw invalid_argument("Неверная дата.");
    }

    // сколько дней прошло до начала каждого месяца невисокосного года.
    const int daysBeforeMonth[12] = {0, 31, 59, 90, 120, 151, 181, 212, 243, 273, 304, 334};

    // считаем дни за полные годы и добавляем лишние дни високосных лет.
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

string timeLabel(int minute) { // делит минуты на часы и остаток
    // деление даёт часы, остаток — минуты, а %02d дописывает ноль слева.
    char time[16];
    snprintf(time, sizeof(time), "%02d:%02d", minute / 60, minute % 60);
    return time;
}

bool isNight(int minute) {
    return minute < 6 * 60 || minute >= 22 * 60;
}
