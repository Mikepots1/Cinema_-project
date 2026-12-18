#include "bookings.h"
#include "cinema.h"
#include "utils.h"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

using namespace std;

// Формат сохраняем прежним, чтобы можно было перенести заказы из версий 6–7.
const string DATA_FILE = "bookings-v6.txt";
const string TEMP_FILE = "bookings-v6.tmp";

int findBooking(const Cinema &cinema, const string &code) {
    for (size_t i = 0; i < cinema.bookings.size(); i++) {
        if (cinema.bookings[i].code == code) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int bookingTotal(const Booking &booking) {
    int total = 0;
    for (int price : booking.prices) {
        total += price;
    }
    return total;
}

static vector<int> readNumbers(const string &text) {
    vector<int> numbers;
    istringstream input(text);
    string item;

    while (getline(input, item, ',')) {
        size_t usedCharacters = 0;
        int number = stoi(item, &usedCharacters);
        if (usedCharacters != item.size()) {
            throw invalid_argument("В файле данных неверное число.");
        }
        numbers.push_back(number);
    }

    return numbers;
}

static bool validStoredBooking(const Cinema &cinema, const Booking &booking) {
    if (!validMovie(cinema, booking.movieId) || booking.code.empty()) {
        return false;
    }

    string allowed = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    if (booking.code.find_first_not_of(allowed) != string::npos) {
        return false;
    }

    if (booking.date.size() != 10 || booking.startMinute < 0 || booking.startMinute >= 24 * 60) {
        return false;
    }

    if (booking.seats.empty() || booking.seats.size() > 6 ||
        booking.seats.size() != booking.prices.size()) {
        return false;
    }

    vector<int> usedSeats;
    for (int seat : booking.seats) {
        if (seat < 1 || seat > 48 || containsNumber(usedSeats, seat)) {
            return false;
        }
        usedSeats.push_back(seat);
    }

    for (int price : booking.prices) {
        if (price <= 0 || price >= 100000) {
            return false;
        }
    }

    return true;
}

void loadBookings(Cinema &cinema) {
    ifstream file(DATA_FILE);
    bool currentFormat = file.is_open();
    bool version4 = false;

    // Поддержка старых файлов. Проверяем их только при отсутствии нового.
    if (!file.is_open()) {
        file.clear();
        file.open("bookings-v4.txt");
        version4 = file.is_open();
    }
    if (!file.is_open()) {
        file.clear();
        file.open("bookings-v3.txt");
    }
    if (!file.is_open()) {
        file.clear();
        file.open("bookings-v2.txt");
    }

    // В старых версиях хранился номер сеанса (0, 1, 2), а не время.
    const int oldTimes[3][3] = {{720, 990, 1200}, {690, 900, 1170}, {600, 840, 1080}};
    const int oldPrices[3] = {450, 350, 300};

    string line;
    while (getline(file, line)) {
        try {
            Booking booking;
            string movieId, minute, seats, status, prices;
            istringstream row(line);

            // Порядок полей в строке: код, дата, фильм, время, имя,
            // номера мест, статус оплаты, цены отдельных мест.
            getline(row, booking.code, '\t');
            getline(row, booking.date, '\t');
            getline(row, movieId, '\t');
            getline(row, minute, '\t');
            getline(row, booking.name, '\t');
            getline(row, seats, '\t');
            getline(row, status, '\t');
            getline(row, prices, '\t');

            booking.movieId = stoi(movieId);
            booking.startMinute = stoi(minute);
            booking.seats = readNumbers(seats);
            booking.paid = (currentFormat || version4) && status == "paid_demo";

            if (currentFormat) {
                booking.prices = readNumbers(prices);
            } else {
                if (booking.movieId < 0 || booking.movieId >= 3 || booking.startMinute < 0 ||
                    booking.startMinute >= 3) {
                    continue;
                }

                booking.startMinute = oldTimes[booking.movieId][booking.startMinute];
                for (size_t i = 0; i < booking.seats.size(); i++) {
                    booking.prices.push_back(oldPrices[booking.movieId]);
                }
            }

            if (validStoredBooking(cinema, booking) && findBooking(cinema, booking.code) == -1) {
                cinema.bookings.push_back(booking);
            }
        } catch (const exception &) {
            // Одна повреждённая строка не должна мешать чтению остальных.
            cerr << "Пропущена повреждённая запись бронирования.\n";
        }
    }
}

void saveBookings(const Cinema &cinema) {
    // Сначала пишем во временный файл. Старый файл остаётся целым при ошибке.
    ofstream file(TEMP_FILE, ios::trunc);
    if (!file) {
        throw runtime_error("Не удалось открыть файл для сохранения.");
    }

    for (const Booking &booking : cinema.bookings) {
        file << booking.code << '\t' << booking.date << '\t';
        file << booking.movieId << '\t' << booking.startMinute << '\t';
        file << booking.name << '\t';

        for (int seat : booking.seats) {
            file << seat << ',';
        }

        // Историческое значение paid_demo нужно для совместимости файлов.
        if (booking.paid) {
            file << "\tpaid_demo\t";
        } else {
            file << "\tunpaid\t";
        }

        for (int price : booking.prices) {
            file << price << ',';
        }
        file << '\n';
    }

    file.close();
    if (!file) {
        throw runtime_error("Не удалось закончить запись бронирований.");
    }

    // Системная функция заменяет старый файл полностью записанным новым.
#ifdef _WIN32
    bool replaced = MoveFileExA(TEMP_FILE.c_str(), DATA_FILE.c_str(),
                                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
#else
    bool replaced = rename(TEMP_FILE.c_str(), DATA_FILE.c_str()) == 0;
#endif
    if (!replaced) {
        throw runtime_error("Не удалось заменить файл бронирований.");
    }
}

Booking makeBooking(const Cinema &cinema, int movieId, int minute, const string &date,
                    const string &name, const vector<int> &seats) {
    Booking booking;
    booking.movieId = movieId;
    booking.startMinute = minute;
    booking.date = date;
    booking.name = name;
    booking.seats = seats;

    random_device random;
    do {
        booking.code = "SUN-" + to_string(random()) + to_string(random());
    } while (findBooking(cinema, booking.code) != -1);

    for (int seat : seats) {
        booking.prices.push_back(getSeatPrice(cinema, movieId, minute, date, seat));
    }

    return booking;
}

void addBooking(Cinema &cinema, const Booking &booking) {
    cinema.bookings.push_back(booking);

    try {
        saveBookings(cinema);
    } catch (...) {
        cinema.bookings.pop_back(); // Откат, если запись на диск не удалась.
        throw;
    }
}

void payBooking(Cinema &cinema, int index) {
    if (cinema.bookings[index].paid) {
        return; // Повторное нажатие не создаёт повторную оплату.
    }

    cinema.bookings[index].paid = true;
    try {
        saveBookings(cinema);
    } catch (...) {
        cinema.bookings[index].paid = false;
        throw;
    }
}

void cancelBooking(Cinema &cinema, int index) {
    Booking cancelled = cinema.bookings[index];
    cinema.bookings.erase(cinema.bookings.begin() + index);

    try {
        saveBookings(cinema);
    } catch (...) {
        cinema.bookings.insert(cinema.bookings.begin() + index, cancelled);
        throw;
    }
}
