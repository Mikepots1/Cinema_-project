#include "routes.h"
#include "bookings.h"
#include "cinema.h"
#include "pages.h"
#include "utils.h"

#include <stdexcept>

using namespace std;

// маршрут — это адрес страницы и действие, которое выполняется по этому адресу.
// например, GET /booking показывает бронь, а POST /pay подтверждает оплату.

static HttpResponse htmlResponse(const string &html, int status = 200) {
    HttpResponse response;
    response.status = status;
    response.body = html;
    return response;
}

static HttpResponse redirectResponse(const string &address) {
    HttpResponse response;
    // браузер получит адрес и откроет его отдельным запросом get.
    response.status = 303;
    response.redirectTo = address;
    return response;
}

static HttpResponse openTicketPage(const Cinema &cinema, const Form &form) {
    string code = getField(form, "code");
    int index = findBooking(cinema, code);
    if (index == -1) {
        return htmlResponse(showMessage("Бронь не найдена или уже отменена."), 404);
    }

    const Booking &booking = cinema.bookings[index];
    // до оплаты по ссылке на билет возвращаем зрителя в «моя бронь».
    if (!booking.paid) {
        return redirectResponse("/booking?code=" + code);
    }
    return htmlResponse(showTicket(cinema, booking));
}

static HttpResponse processBookingForm(Cinema &cinema, const Form &form, bool onlyCalculate) {
    int movieId = getNumber(form, "movie", -1);
    int minute = getNumber(form, "time", -1);
    string date = getField(form, "day");
    string name = getField(form, "name");

    if (!validDate(date) || !validSession(cinema, movieId, minute, date)) {
        return htmlResponse(showMessage("Сеанс не найден. Проверь дату и время."), 400);
    }

    // форма может содержать несколько полей seat, по одному для каждого выбранного места.
    vector<int> seats = getSelectedSeats(form);
    if (seats.empty()) {
        return htmlResponse(showMessage("Выбери от 1 до 6 мест."), 400);
    }

    // если занято хотя бы одно кресло, оформление всего заказа прерывается.
    for (int seat : seats) {
        if (isOccupied(cinema, movieId, minute, date, seat)) {
            return htmlResponse(showMessage("Одно из выбранных мест уже занято. "
                                            "Открой сеанс и выбери другое."), 409);
        }
    }

    // при расчёте возвращаем ту же страницу с итогом. запись о брони ещё не создаём.
    if (onlyCalculate) {
        return htmlResponse(showSession(cinema, form));
    }

    // имя нужно для заказа, а цену можно посчитать до его ввода.
    if (!validName(name)) {
        return htmlResponse(showMessage("Укажи имя длиной до 80 символов."), 400);
    }

    Booking booking = makeBooking(cinema, movieId, minute, date, name, seats);
    addBooking(cinema, booking);
    // после записи браузер открывает бронь отдельным запросом.
    return redirectResponse("/booking?code=" + booking.code);
}

static HttpResponse openStaticFile(const string &file, const string &type) {
    HttpResponse response;
    try {
        response.body = readFile(file);
        response.contentType = type;
    } catch (const runtime_error &) {
        response.status = 404;
        response.contentType = "text/plain; charset=utf-8";
        response.body = "File not found";
    }
    return response;
}

HttpResponse handleRequest(Cinema &cinema, const HttpRequest &request) {
    // отделяем адрес от параметров: /session и movie=0&time=720.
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
        if (path == "/ticket") {
            return openTicketPage(cinema, query);
        }
        if (path == "/style.css") {
            return openStaticFile("static/style.css", "text/css; charset=utf-8");
        }

        // браузеру выдаём только известные постеры, а не любой файл с диска.
        for (const Movie &movie : cinema.movies) {
            if (path == "/assets/" + movie.posterFile) {
                return openStaticFile("assets/" + movie.posterFile, "image/jpeg");
            }
        }
    }

    // при post данные формы приходят в теле запроса.
    if (request.method == "POST") {
        Form form = parseForm(request.body);

        if (path == "/quote" || path == "/reserve") {
            return processBookingForm(cinema, form, path == "/quote");
        }
        if (path == "/pay" || path == "/cancel") {
            string code = getField(form, "code");
            int index = findBooking(cinema, code);
            if (index == -1) {
                return htmlResponse(showMessage("Бронь не найдена или уже отменена."), 404);
            }

            if (path == "/pay") {
                // сначала сохраняем статус оплаты, затем отправляем браузер на билет.
                payBooking(cinema, index);
                return redirectResponse("/ticket?code=" + code);
            }

            cancelBooking(cinema, index);
            return htmlResponse(showCancellation());
        }
    }

    return htmlResponse(showMessage("Такой страницы нет."), 404);
}
