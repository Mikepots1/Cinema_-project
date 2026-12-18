#pragma once

#include "models.h"

std::string readFile(const std::string &path); // читает файл по указанному пути и возвращает его содержимое строкой.
std::string readTemplate(const std::string &name); // читает шаблон по имени из папки templates.
void setValue(std::string &html, const std::string &name, const std::string &value); // заменяет метку в переданной строке html, например {{TIME}} на 12:30.
std::string escapeHtml(const std::string &text); // заменяет специальные символы, чтобы браузер показал их как обычный текст.

// разбор данных, которые прислал браузер.
Form parseForm(const std::string &text); // разбивает строку вида seat=25&seat=41 на пары «имя поля — значение».
std::string getField(const Form &form, const std::string &name, // ищет первое поле с указанным именем и возвращает его значение.
                     const std::string &defaultValue = ""); // если поля нет, возвращает запасное значение. по умолчанию это пустая строка.
int getNumber(const Form &form, const std::string &name, int defaultValue = 0); // читает поле как целое число. если поля нет или оно пустое, берёт запасное значение.
bool containsNumber(const std::vector<int> &numbers, int number); // возвращает true, если число есть в списке.
std::vector<int> getSelectedSeats(const Form &form); // собирает все поля seat, убирает повторы, проверяет номера от 1 до 48 и лимит в шесть мест.
bool validName(const std::string &name); // проверяет длину имени, наличие символов кроме пробелов и отсутствие управляющих символов.

// даты и время.
std::vector<std::string> getDates(); // возвращает список из семи дат, начиная с сегодняшней.
bool validDate(const std::string &date); // возвращает true, если выбранная дата есть в списке доступных дат.
int getDayNumber(const std::string &date); // переводит дату в порядковый номер дня, который используется при расчёте афиши.
std::string dateLabel(const std::string &date); // делает короткую подпись из даты, например из 2026-12-22 получает 22.12.
std::string timeLabel(int minute); // переводит минуты от полуночи в часы и минуты, например 750 в 12:30.
bool isNight(int minute); // возвращает true для сеансов до 06:00 или начиная с 22:00.