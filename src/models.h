#pragma once

#include <string>
#include <vector>

struct SessionTime {
    int minute = 0;    // минуты от полуночи
    int surcharge = 0; // надбавка к базовой цене фильма
};

struct Movie { // данные по фильму
    std::string title;
    std::string genre;
    std::string director;
    std::string description;
    std::string posterFile;
    int year = 0;
    int basePrice = 0;
    std::vector<SessionTime> times; // список, каждый элемент которого описывает один показ
};

// в seats и prices один индекс относится к одному креслу.
struct Booking {
    std::string code;
    std::string date;
    std::string name;
    int movieId = 0;
    int startMinute = 0;
    std::vector<int> seats; // содер. номер кресла
    bool paid = false; // при создании заказ ожидает оплаты.
    std::vector<int> prices; // цена каждого места на момент бронирования.
};

// каталог и брони хранятся вместе и передаются серверу одним объектом.
struct Cinema {
    std::vector<Movie> movies; // список фильмов
    std::vector<Booking> bookings; // список броней
};

// HTML-форма(данные вводимые).name=Анна или value=25.
struct FormField {
    std::string name;
    std::string value;
};

struct Form { 
    std::vector<FormField> fields; // позволяет выбор нескольких мест
};

struct HttpRequest { // данные запроса браузера
    std::string method; 
    std::string target; 
    std::string body;
};

struct HttpResponse { // ответ сервера
    int status = 200;
    std::string body;
    std::string contentType = "text/html; charset=utf-8";
    // этот адрес отправляется браузеру
    std::string redirectTo;
};
