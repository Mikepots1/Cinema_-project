#include "cinema.h"
#include "utils.h"

#include <stdexcept>

using namespace std;

bool validMovie(const Cinema &cinema, int movieId) { // проверка на номер фильма
    return movieId >= 0 && movieId < static_cast<int>(cinema.movies.size());
}

vector<int> getDailyMovies(const string &date) {
    // это номера фильмов в каталоге.
    const int rotation[12] = {0, 5, 2, 8, 4, 10, 1, 7, 3, 9, 6, 11};
    int start = (getDayNumber(date) % 12) * 5 % 12; // позволяет продолжить выбор с начала массива, если дошли до конца
    vector<int> programme;

    // берём пять позиций подряд. остаток от деления возвращает индекс в начало массива.
    for (int i = 0; i < 5; i++) {
        int position = (start + i) % 12;
        programme.push_back(rotation[position]); // добавляем эл. в конец списка
    }

    return programme;
}

bool moviePlaysOn(const Cinema &cinema, int movieId, const string &date) { // проверка на наличие фильма в афише
    return validMovie(cinema, movieId) && containsNumber(getDailyMovies(date), movieId);
}

vector<SessionTime> getSessions(const Cinema &cinema, int movieId, const string &date) { 
    if (!moviePlaysOn(cinema, movieId, date)) {
        return {}; // возврат пустого списка
    }

    // копируем базовое расписание. Каталог при этом не изменяется.
    vector<SessionTime> times = cinema.movies[movieId].times;
    // для одной даты и фильма поправка всегда одинакова: от −20 до +10 минут.
    int shift = ((getDayNumber(date) + 2 * movieId) % 7) * 5 - 20;

    for (SessionTime &session : times) {
        session.minute += shift;
    }

    return times;
}

bool validSession(const Cinema &cinema, int movieId, int minute, const string &date) { // существует ли показ с указанным временем на выбранную дату
    vector<SessionTime> times = getSessions(cinema, movieId, date); // смотрим полное совпадение по времени

    for (const SessionTime &session : times) {
        if (session.minute == minute) {
            return true;
        }
    }
    return false;
}

bool hasNightSession(const vector<SessionTime> &times) { // проверка на ночной сеанс
    for (const SessionTime &session : times) {
        if (isNight(session.minute)) {
            return true;
        }
    }
    return false;
}

int firstSession(const vector<SessionTime> &times, bool onlyNight) { // смотрим самый ранний показ
    if (onlyNight) {
        for (const SessionTime &session : times) {
            if (isNight(session.minute)) {
                return session.minute;
            }
        }
    }
    return times.front().minute;
}

int getBasePrice(const Cinema &cinema, int movieId, int minute, const string &date) {
    vector<SessionTime> times = getSessions(cinema, movieId, date);

    for (const SessionTime &session : times) {
        if (session.minute == minute) {
            return cinema.movies[movieId].basePrice + session.surcharge; // расчет стоимости после нахождения нужного сеанса
        }
    }

    // без подходящего показа тариф вычислить нельзя.
    throw invalid_argument("Сеанс не найден.");
}

int getSeatCategory(int seat) { // категории кресел
    if (seat <= 24) {
        return 0; // стандарт: ряды 1–3.
    }
    if (seat <= 40) {
        return 1; // комфорт: ряды 4–5.
    }
    return 2; // vip: ряд 6.
}

string categoryName(int category) {
    static const char *names[] = {"Стандарт", "Комфорт", "VIP"};
    // индекс категории совпадает с её номером, который возвращает getSeatCategory.
    return names[category];
}

string categoryDescription(int category) {
    static const char *descriptions[] = {
        "Ряды 1–3 · обычное кресло",
        "Ряды 4–5 · широкое кресло",
        "Ряд 6 · кресло-реклайнер"
    };
    return descriptions[category];
}

int getSeatPrice(int sessionPrice, int category) {
    // надбавка по категории равна 0, 150 или 300 рублям.
    return sessionPrice + category * 150;
}
// у каждой брони сравнивает фильм, дату и время. При совпадении проверяет, есть ли нужное кресло в списке seats
bool isOccupied(const Cinema &cinema, int movieId, int minute, const string &date, int seat) { // & позволяет читать существующую бронь без копирования, 
    for (const Booking &booking : cinema.bookings) {                                           // а const запрещает менять её через эту ссылку.
        if (booking.movieId == movieId && booking.startMinute == minute && booking.date == date &&
            containsNumber(booking.seats, seat)) {
            return true;
        }
    }
    return false;
}

// перебирает кресла от дешёвых к дорогим, поэтому первое свободное даёт цену «от».
int getAvailablePrice(const Cinema &cinema, int movieId, int minute, const string &date,
                      int sessionPrice) {
    for (int seat = 1; seat <= 48; seat++) {
        if (!isOccupied(cinema, movieId, minute, date, seat)) {
            return getSeatPrice(sessionPrice, getSeatCategory(seat));
        }
    }
    return -1; // -1 означает, что свободных кресел нет.
}
