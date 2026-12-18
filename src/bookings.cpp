#include "bookings.h"
#include "cinema.h"
#include "utils.h"

#include <fstream>
#include <iostream>
#include <random>
#include <sstream>
#include <stdexcept>

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

using namespace std;

static const string DATA_FILE = "bookings.txt";
static const string TEMP_FILE = "bookings.tmp";

int findBooking(const Cinema &cinema, const string &code) { // поиск заказа по коду
    for (size_t i = 0; i < cinema.bookings.size(); i++) {
        if (cinema.bookings[i].code == code) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int bookingTotal(const Booking &booking) { // общая сумма заказа
    int total = 0;
    for (int price : booking.prices) {
        total += price;
    }
    return total;
}

static vector<int> readNumbers(const string &text) { // читает список чисел через запятую
    vector<int> numbers;
    istringstream input(text);
    string item;

    // разбиваем поле по запятым. так читаются номера кресел и их цены.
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

    // код попадает в адрес страницы, а каждой позиции в списке мест нужна своя цена.
    const string allowed = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-";
    if (booking.code.find_first_not_of(allowed) != string::npos ||
        booking.date.size() != 10 || booking.startMinute < 0 || booking.startMinute >= 24 * 60 ||
        booking.seats.empty() || booking.seats.size() > 6 ||
        booking.seats.size() != booking.prices.size()) {
        return false;
    }

    vector<int> usedSeats;
    for (size_t i = 0; i < booking.seats.size(); i++) {
        int seat = booking.seats[i];
        // размеры списков уже проверены, поэтому берём цену по тому же индексу.
        int price = booking.prices[i];
        if (seat < 1 || seat > 48 || containsNumber(usedSeats, seat) ||
            price <= 0 || price >= 100000) {
            return false;
        }
        usedSeats.push_back(seat);
    }

    return true;
}

void loadBookings(Cinema &cinema) { // чтение файла построчно при запуске
    ifstream file(DATA_FILE);
    string line;
    while (getline(file, line)) { // одна строка - одна бронь
        try {
            Booking booking;
            string movieId, minute, seats, status, prices;
            istringstream row(line);

            // порядок полей в строке: код, дата, фильм, время, имя,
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
            booking.paid = status == "paid";
            booking.prices = readNumbers(prices);

            // повторный код пропускаем, чтобы поиск по номеру возвращал один заказ.
            if ((status == "paid" || status == "unpaid") && validStoredBooking(cinema, booking) &&
                findBooking(cinema, booking.code) == -1) {
                cinema.bookings.push_back(booking);
            }
        } catch (const exception &) {
            // одна повреждённая строка не должна мешать чтению остальных.
            cerr << "Пропущена повреждённая запись бронирования.\n";
        }
    }
}

static void saveBookings(const Cinema &cinema) {
    // сначала пишем во временный файл. 
    ofstream file(TEMP_FILE, ios::trunc); // ios::trunc очищает содержимое открываемого файла.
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

        file << '\t' << (booking.paid ? "paid" : "unpaid") << '\t'; // проверка на оплату

        for (int price : booking.prices) {
            file << price << ',';
        }
        file << '\n';
    }

    // после закрытия проверяем запись, прежде чем заменять основной файл.
    file.close();
    if (!file) {
        throw runtime_error("Не удалось закончить запись бронирований.");
    }

    // системная функция заменяет старый файл полностью записанным новым.
    bool replaced = MoveFileExA(TEMP_FILE.c_str(), DATA_FILE.c_str(),
                                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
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
    // повторяем генерацию только в случае, если такой номер уже есть.
    do {
        booking.code = "SUN-" + to_string(random()) + to_string(random());
    } while (findBooking(cinema, booking.code) != -1);

    // тариф один для всего заказа. дальше меняется только надбавка кресла.
    int sessionPrice = getBasePrice(cinema, movieId, minute, date);
    // цена каждого места фиксируется в момент бронирования.
    for (int seat : seats) {
        booking.prices.push_back(getSeatPrice(sessionPrice, getSeatCategory(seat)));
    }

    return booking;
}

void addBooking(Cinema &cinema, const Booking &booking) {
    cinema.bookings.push_back(booking);

    try {
        saveBookings(cinema);
    } catch (...) {
        cinema.bookings.pop_back(); // откат, если запись на диск не удалась.
        throw;
    }
}

void payBooking(Cinema &cinema, int index) {
    if (cinema.bookings[index].paid) {
        return; // повторное нажатие не создаёт повторную оплату.
    }

    // статус меняем в памяти и сразу записываем на диск. при сбое вернём прежний статус.
    cinema.bookings[index].paid = true;
    try {
        saveBookings(cinema);
    } catch (...) {
        cinema.bookings[index].paid = false;
        throw;
    }
}

void cancelBooking(Cinema &cinema, int index) {
    // держим копию заказа, чтобы вернуть его на прежнюю позицию при ошибке записи.
    Booking cancelled = cinema.bookings[index];
    cinema.bookings.erase(cinema.bookings.begin() + index);

    try {
        saveBookings(cinema);
    } catch (...) {
        cinema.bookings.insert(cinema.bookings.begin() + index, cancelled);
        throw;
    }
}
