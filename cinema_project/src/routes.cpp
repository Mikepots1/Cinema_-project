#include "routes.h"
#include "bookings.h"
#include "cinema.h"
#include "pages.h"
#include "utils.h"

#include <fstream>

using namespace std;

// Маршрут — это адрес страницы и действие, которое выполняется по этому адресу.
// Например, GET /booking показывает бронь, а POST /pay подтверждает оплату.

static HttpResponse htmlResponse(const string &html, int status = 200) {
    HttpResponse response;
    response.status = status;
    response.body = html;
    return response;
}

static HttpResponse redirectResponse(const string &address) {
    HttpResponse response;
    response.status = 303;
    response.redirectTo = address;
    return response;
}

static HttpResponse openBookingPage(const Cinema &cinema, const string &path, const Form &form) {
    string code = getField(form, "code");
    int index = findBooking(cinema, code);
    if (index == -1) {
        return htmlResponse(showMessage("Бронь не найдена или уже отменена."), 404);
    }

    const Booking &booking = cinema.bookings[index];
    if (path == "/ticket") {
        if (!booking.paid) {
            return redirectResponse("/payment?code=" + code);
        }
        return htmlResponse(showTicket(cinema, booking));
    }

    if (booking.paid) {
        return redirectResponse("/ticket?code=" + code);
    }
    return htmlResponse(showPayment(cinema, booking));
}

static HttpResponse processBookingForm(Cinema &cinema, const Form &form, bool onlyCalculate) {
    int movieId = getNumber(form, "movie", -1);
    int minute = getNumber(form, "time", -1);
    string date = getField(form, "day");
    string name = getField(form, "name");

    if (!validDate(date) || !validSession(cinema, movieId, minute, date)) {
        return htmlResponse(showMessage("Сеанс не найден. Проверь дату и время."), 400);
    }

    vector<int> seats = getSelectedSeats(form);
    if (seats.empty()) {
        return htmlResponse(showMessage("Выбери от 1 до 6 мест."), 400);
    }

    for (int seat : seats) {
        if (isOccupied(cinema, movieId, minute, date, seat)) {
            string text = "Одно из выбранных мест уже занято. ";
            text += "Открой сеанс и выбери другое.";
            return htmlResponse(showMessage(text), 409);
        }
    }

    if (onlyCalculate) {
        return htmlResponse(showSession(cinema, form));
    }

    if (!validName(name)) {
        return htmlResponse(showMessage("Укажи имя длиной до 80 символов."), 400);
    }

    Booking booking = makeBooking(cinema, movieId, minute, date, name, seats);
    addBooking(cinema, booking);
    return redirectResponse("/booking?code=" + booking.code);
}

static HttpResponse openStaticFile(const string &file, const string &type) {
    ifstream check(file, ios::binary);
    if (!check) {
        HttpResponse response;
        response.status = 404;
        response.contentType = "text/plain; charset=utf-8";
        response.body = "File not found";
        return response;
    }
    check.close();

    HttpResponse response;
    response.body = readFile(file);
    response.contentType = type;
    return response;
}

HttpResponse handleRequest(Cinema &cinema, const HttpRequest &request) {
    // Отделяем адрес от параметров: /session и movie=0&time=720.
    string path = request.target;
    Form query;
    size_t separator = path.find('?');
    if (separator != string::npos) {
        query = parseForm(path.substr(separator + 1));
        path = path.substr(0, separator);
    }

    if (request.method == "GET") {
        if (path == "/") {
            return htmlResponse(showHome(cinema, query));
        }
        if (path == "/session") {
            return htmlResponse(showSession(cinema, query));
        }
        if (path == "/booking") {
            return htmlResponse(showBooking(cinema, query));
        }
        if (path == "/payment" || path == "/demo-payment" || path == "/ticket") {
            return openBookingPage(cinema, path, query);
        }
        if (path == "/style.css") {
            return openStaticFile("static/style.css", "text/css; charset=utf-8");
        }

        // Браузеру выдаём только известные постеры, а не любой файл с диска.
        for (const Movie &movie : cinema.movies) {
            if (path == "/assets/" + movie.posterFile) {
                return openStaticFile("assets/" + movie.posterFile, "image/jpeg");
            }
        }
    }

    if (request.method == "POST") {
        Form form = parseForm(request.body);

        if (path == "/quote") {
            return processBookingForm(cinema, form, true);
        }
        if (path == "/reserve") {
            return processBookingForm(cinema, form, false);
        }
        if (path == "/pay" || path == "/cancel") {
            string code = getField(form, "code");
            int index = findBooking(cinema, code);
            if (index == -1) {
                return htmlResponse(showMessage("Бронь не найдена или уже отменена."), 404);
            }

            if (path == "/pay") {
                payBooking(cinema, index);
                return redirectResponse("/ticket?code=" + code);
            }

            cancelBooking(cinema, index);
            return htmlResponse(showCancellation());
        }
    }

    return htmlResponse(showMessage("Такой страницы нет."), 404);
}
