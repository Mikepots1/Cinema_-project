#pragma once

#include <string>
#include <vector>

// Все данные проекта — обычные структуры, без наследования и сложных классов.

struct SessionTime {
    int minute = 0;    // Минуты от полуночи: 12:30 = 12 * 60 + 30.
    int surcharge = 0; // Надбавка к базовой цене фильма, в рублях.
};

struct Movie {
    std::string title;
    std::string genre;
    std::string director;
    std::string description;
    std::string posterFile;
    int year = 0;
    int basePrice = 0;
    std::vector<SessionTime> times;
};

struct Booking {
    std::string code;
    std::string date;
    std::string name;
    int movieId = 0;
    int startMinute = 0;
    std::vector<int> seats;
    bool paid = false;
    std::vector<int> prices; // Цена каждого места на момент бронирования.
};

struct Cinema {
    std::vector<Movie> movies;
    std::vector<Booking> bookings;
};

// Данные HTML-формы. Например, name=Анна или seat=25.
// Одинаковых полей может быть несколько: так браузер передаёт выбранные места.
struct FormField {
    std::string name;
    std::string value;
};

struct Form {
    std::vector<FormField> fields;
};

struct HttpRequest {
    std::string method; // GET — открыть страницу, POST — отправить форму.
    std::string target; // Например, /session?movie=0&time=720.
    std::string body;
};

struct HttpResponse {
    int status = 200;
    std::string body;
    std::string contentType = "text/html; charset=utf-8";
    std::string redirectTo;
};
