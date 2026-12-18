#include "cinema.h"
#include "utils.h"

#include <stdexcept>

using namespace std;

bool validMovie(const Cinema &cinema, int movieId) {
    return movieId >= 0 && movieId < static_cast<int>(cinema.movies.size());
}

vector<int> getDailyMovies(const string &date) {
    // Это номера фильмов в каталоге. Каждый день берём следующие пять номеров.
    const int rotation[12] = {0, 5, 2, 8, 4, 10, 1, 7, 3, 9, 6, 11};
    int start = (getDayNumber(date) % 12) * 5 % 12;
    vector<int> programme;

    for (int i = 0; i < 5; i++) {
        int position = (start + i) % 12;
        programme.push_back(rotation[position]);
    }

    return programme;
}

bool moviePlaysOn(const Cinema &cinema, int movieId, const string &date) {
    if (!validMovie(cinema, movieId)) {
        return false;
    }
    return containsNumber(getDailyMovies(date), movieId);
}

vector<SessionTime> getSessions(const Cinema &cinema, int movieId, const string &date) {
    if (!moviePlaysOn(cinema, movieId, date)) {
        return {};
    }

    // Копируем базовое расписание. Каталог при этом не изменяется.
    vector<SessionTime> times = cinema.movies[movieId].times;
    int shift = ((getDayNumber(date) + 2 * movieId) % 7) * 5 - 20;

    for (SessionTime &session : times) {
        session.minute += shift;
    }

    return times;
}

bool validSession(const Cinema &cinema, int movieId, int minute, const string &date) {
    vector<SessionTime> times = getSessions(cinema, movieId, date);

    for (const SessionTime &session : times) {
        if (session.minute == minute) {
            return true;
        }
    }
    return false;
}

bool hasNightSession(const vector<SessionTime> &times) {
    for (const SessionTime &session : times) {
        if (isNight(session.minute)) {
            return true;
        }
    }
    return false;
}

int firstSession(const vector<SessionTime> &times, bool onlyNight) {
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
            return cinema.movies[movieId].basePrice + session.surcharge;
        }
    }

    throw invalid_argument("Сеанс не найден.");
}

int getSeatCategory(int seat) {
    if (seat <= 24) {
        return 0; // Стандарт: ряды 1–3.
    }
    if (seat <= 40) {
        return 1; // Комфорт: ряды 4–5.
    }
    return 2; // VIP: ряд 6.
}

string categoryName(int category) {
    if (category == 0) {
        return "Стандарт";
    }
    if (category == 1) {
        return "Комфорт";
    }
    return "VIP";
}

string categoryDescription(int category) {
    if (category == 0) {
        return "Ряды 1–3 · обычное кресло";
    }
    if (category == 1) {
        return "Ряды 4–5 · широкое кресло";
    }
    return "Ряд 6 · кресло-реклайнер";
}

int getSeatPrice(const Cinema &cinema, int movieId, int minute, const string &date, int seat) {
    int category = getSeatCategory(seat);
    int surcharge = category * 150;
    return getBasePrice(cinema, movieId, minute, date) + surcharge;
}

bool isOccupied(const Cinema &cinema, int movieId, int minute, const string &date, int seat) {
    for (const Booking &booking : cinema.bookings) {
        if (booking.movieId == movieId && booking.startMinute == minute && booking.date == date &&
            containsNumber(booking.seats, seat)) {
            return true;
        }
    }
    return false;
}

int getAvailablePrice(const Cinema &cinema, int movieId, int minute, const string &date) {
    int lowestPrice = -1; // -1 означает, что свободных кресел нет.

    for (int seat = 1; seat <= 48; seat++) {
        if (isOccupied(cinema, movieId, minute, date, seat)) {
            continue;
        }

        int price = getSeatPrice(cinema, movieId, minute, date, seat);
        if (lowestPrice == -1 || price < lowestPrice) {
            lowestPrice = price;
        }
    }

    return lowestPrice;
}
