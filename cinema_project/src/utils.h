#pragma once

#include "models.h"

// Текстовые файлы и HTML-шаблоны.
std::string readFile(const std::string &path);
std::string readTemplate(const std::string &name);
void setValue(std::string &html, const std::string &name, const std::string &value);
std::string escapeHtml(const std::string &text);

// Разбор данных, которые прислал браузер.
Form parseForm(const std::string &text);
std::string getField(const Form &form, const std::string &name,
                     const std::string &defaultValue = "");
int getNumber(const Form &form, const std::string &name, int defaultValue = 0);
bool containsNumber(const std::vector<int> &numbers, int number);
std::vector<int> getSelectedSeats(const Form &form);
bool validName(const std::string &name);

// Даты и время.
std::vector<std::string> getDates();
bool validDate(const std::string &date);
int getDayNumber(const std::string &date);
std::string dateLabel(const std::string &date);
std::string timeLabel(int minute);
bool isNight(int minute);
