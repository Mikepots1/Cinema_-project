#include "pages.h"
#include "bookings.h"
#include "cinema.h"
#include "utils.h"

using namespace std;

static string wrapPage(const string &content) { // вставляет готовое содержимое в общий layout.html
    string html = readTemplate("layout.html");
    setValue(html, "CONTENT", content);
    return html;
}

static string sessionUrl(int movieId, const string &date, int minute = -1) {
    // фильм и дату передаём всегда. время добавляем, если выбран конкретный показ.
    string url = "/session?movie=" + to_string(movieId) + "&day=" + date;
    if (minute >= 0) {
        url += "&time=" + to_string(minute);
    }
    return url;
}

static void fillMovie(string &html, const Movie &movie, int movieId) {
    setValue(html, "MOVIE_ID", to_string(movieId));
    // текст из каталога экранируем перед вставкой в html.
    setValue(html, "MOVIE_TITLE", escapeHtml(movie.title));
    setValue(html, "GENRE", escapeHtml(movie.genre));
    setValue(html, "YEAR", to_string(movie.year));
    setValue(html, "DIRECTOR", escapeHtml(movie.director));
    setValue(html, "DESCRIPTION", escapeHtml(movie.description));
    setValue(html, "POSTER_FILE", escapeHtml(movie.posterFile));
    setValue(html, "HALL", to_string(movieId + 1));
}

static string nightLabel(int minute, bool compact = false) {
    if (!isNight(minute)) {
        return "";
    }
    return readTemplate(compact ? "night-mini.html" : "night-badge.html");
}

static string makeDateTab(const string &url, const string &label, bool active) {
    string html = readTemplate("date-tab.html");
    setValue(html, "URL", escapeHtml(url));
    setValue(html, "LABEL", escapeHtml(label));

    setValue(html, "ACTIVE_CLASS", active ? "active" : "");
    return html;
}

static string makeNote(const string &text) {
    string html = readTemplate("note.html");
    setValue(html, "TEXT", escapeHtml(text));
    return html;
}

static string messagePage(const string &heading, const string &message, const string &button) {
    string html = readTemplate("message.html");
    setValue(html, "HEADING", heading);
    setValue(html, "MESSAGE", escapeHtml(message));
    setValue(html, "BUTTON_TEXT", button);
    return wrapPage(html);
}

string showMessage(const string &message) {
    return messagePage("Проверь данные", message, "Вернуться к афише →");
}

static string makeTimeChips(const Cinema &cinema, int movieId, const string &date,
                            const vector<SessionTime> &times, bool onlyNight) {
    string result;

    for (const SessionTime &session : times) {
        if (onlyNight && !isNight(session.minute)) {
            continue;
        }

        // прибавляем поправку показа и передаём тариф для поиска цены «от».
        int sessionPrice = cinema.movies[movieId].basePrice + session.surcharge;
        int price = getAvailablePrice(cinema, movieId, session.minute, date, sessionPrice);
        string chip = readTemplate(price == -1 ? "sold-out-chip.html" : "time-chip.html");
        // ссылку и цену подставляем только для показа со свободными креслами.
        if (price != -1) {
            setValue(chip, "URL", escapeHtml(sessionUrl(movieId, date, session.minute)));
            setValue(chip, "PRICE", to_string(price));
        }

        setValue(chip, "TIME", timeLabel(session.minute));
        setValue(chip, "NIGHT_LABEL", nightLabel(session.minute, true));
        result += chip;
    }

    return result;
}

static string makeFilmCard(const Cinema &cinema, int movieId, const string &date,
                            const vector<SessionTime> &times, bool onlyNight) {
    int minute = firstSession(times, onlyNight);
    string html = readTemplate("film-card.html");

    fillMovie(html, cinema.movies[movieId], movieId);
    setValue(html, "SESSION_URL", escapeHtml(sessionUrl(movieId, date, minute)));
    setValue(html, "DATE_LABEL", dateLabel(date));
    setValue(html, "TIME_CHIPS", makeTimeChips(cinema, movieId, date, times, onlyNight));
    return html;
}

string showHome(const Cinema &cinema, const Form &form) {
    vector<string> dates = getDates();
    string date = getField(form, "day", dates.front());
    bool onlyNight = getField(form, "night") == "1";

    if (!validDate(date)) {
        return showMessage("Выбери дату в ближайшие семь дней.");
    }

    vector<int> programme = getDailyMovies(date);
    int featuredMovie = programme.front();
    string cards;

    for (int movieId : programme) {
        vector<SessionTime> times = getSessions(cinema, movieId, date);
        if (onlyNight && !hasNightSession(times)) {
            continue;
        }
        // на большой карточке показываем первый фильм, прошедший фильтр.
        if (cards.empty()) {
            featuredMovie = movieId;
        }
        cards += makeFilmCard(cinema, movieId, date, times, onlyNight);
    }

    string tabs;
    for (const string &availableDate : dates) {
        string url = "/?day=" + availableDate;
        if (onlyNight) {
            url += "&night=1";
        }
        url += "#films";

        string label = dateLabel(availableDate);
        if (availableDate == dates.front()) {
            label += " · Сегодня";
        }
        tabs += makeDateTab(url, label, availableDate == date);
    }

    string html = readTemplate("home.html");
    fillMovie(html, cinema.movies[featuredMovie], featuredMovie);
    setValue(html, "FEATURED_URL", escapeHtml(sessionUrl(featuredMovie, date)));
    setValue(html, "DATE", date);
    setValue(html, "DATE_LABEL", dateLabel(date));
    setValue(html, "MIN_DATE", dates.front());
    setValue(html, "MAX_DATE", dates.back());
    setValue(html, "DATE_TABS", tabs);
    setValue(html, "FILM_CARDS", cards);

    setValue(html, "NIGHT_CHECKED", onlyNight ? "checked" : "");
    return wrapPage(html);
}

static string showOtherDates(const Cinema &cinema, int movieId, const string &date) {
    string tabs;
    for (const string &availableDate : getDates()) {
        if (moviePlaysOn(cinema, movieId, availableDate)) {
            tabs += makeDateTab(sessionUrl(movieId, availableDate),
                                dateLabel(availableDate) + " · Выбрать сеанс", false);
        }
    }

    string html = readTemplate("no-sessions.html");
    fillMovie(html, cinema.movies[movieId], movieId);
    setValue(html, "DATE", date);
    setValue(html, "DATE_LABEL", dateLabel(date));
    setValue(html, "OTHER_DATES", tabs);
    return wrapPage(html);
}

static string makeTimeOptions(const vector<SessionTime> &times, int selectedMinute) {
    string result;

    for (const SessionTime &session : times) {
        string html = readTemplate("time-option.html");
        setValue(html, "MINUTE", to_string(session.minute));
        setValue(html, "TIME", timeLabel(session.minute));
        setValue(html, "SELECTED", session.minute == selectedMinute ? "selected" : "");
        setValue(html, "NIGHT_TEXT", isNight(session.minute) ? " · Ночной" : "");
        result += html;
    }

    return result;
}

static string makeCategories(int sessionPrice) {
    string result;

    for (int category = 0; category < 3; category++) {
        string html = readTemplate("category.html");
        setValue(html, "CATEGORY", to_string(category));
        setValue(html, "CATEGORY_NAME", categoryName(category));
        setValue(html, "DESCRIPTION", categoryDescription(category));
        setValue(html, "PRICE", to_string(getSeatPrice(sessionPrice, category)));
        setValue(html, "ICON", readTemplate("chair-" + to_string(category) + ".svg"));
        result += html;
    }

    return result;
}

static string makeSeats(const Cinema &cinema, int movieId, int minute, const string &date,
                        int sessionPrice, const vector<int> &selected) {
    string result;

    for (int row = 1; row <= 6; row++) {
        string rowLabel = readTemplate("row-label.html");
        setValue(rowLabel, "ROW", to_string(row));
        result += rowLabel;

        for (int column = 1; column <= 8; column++) {
            // один номер кресла используется и в форме, и в сохранённой брони.
            int seat = (row - 1) * 8 + column;
            int category = getSeatCategory(seat);
            int price = getSeatPrice(sessionPrice, category);
            bool occupied = isOccupied(cinema, movieId, minute, date, seat);

            string description = "Ряд " + to_string(row) + ", место " + to_string(column);
            description += " · " + categoryName(category) + " · " + to_string(price) + " ₽";

            // занятое кресло отключаем. если кресло свободно, можно восстановить отметку из формы.
            string inputState;
            if (occupied) {
                inputState = "disabled";
            } else if (containsNumber(selected, seat)) {
                inputState = "checked";
            }

            string html = readTemplate("seat.html");
            setValue(html, "CATEGORY", to_string(category));
            setValue(html, "TAKEN_CLASS", occupied ? "taken" : "");
            setValue(html, "SEAT_DESCRIPTION", description);
            setValue(html, "SEAT", to_string(seat));
            setValue(html, "COLUMN", to_string(column));
            setValue(html, "PRICE", to_string(price));
            setValue(html, "INPUT_STATE", inputState);
            setValue(html, "ICON", readTemplate("chair-" + to_string(category) + ".svg"));
            result += html;
        }
    }

    return result;
}

string showSession(const Cinema &cinema, const Form &form) {
    int movieId = getNumber(form, "movie", 0);
    if (!validMovie(cinema, movieId)) {
        return showMessage("Фильм не найден.");
    }

    vector<string> dates = getDates();
    string date = getField(form, "day", dates.front());
    if (!validDate(date)) {
        return showMessage("Выбери дату в ближайшие семь дней.");
    }

    vector<SessionTime> times = getSessions(cinema, movieId, date);
    if (times.empty()) {
        return showOtherDates(cinema, movieId, date);
    }

    int minute = getNumber(form, "time", times.front().minute);
    // при смене даты прежнее время может отсутствовать. тогда показываем первый сеанс и подсказку.
    string scheduleNote;
    if (!validSession(cinema, movieId, minute, date)) {
        minute = times.front().minute;
        scheduleNote = makeNote("На выбранную дату другое расписание. "
                                "Выбери подходящее время из списка.");
    }

    vector<int> selected = getSelectedSeats(form);
    int sessionPrice = getBasePrice(cinema, movieId, minute, date);
    int total = 0;
    for (int seat : selected) {
        total += getSeatPrice(sessionPrice, getSeatCategory(seat));
    }

    int availablePrice = getAvailablePrice(cinema, movieId, minute, date, sessionPrice);
    string priceText;
    string priceDescription;
    // до выбора кресел показываем цену «от», после выбора — сумму этих мест.
    if (selected.empty()) {
        priceText = availablePrice == -1 ? "Мест нет" : "от " + to_string(availablePrice) + " ₽";
        priceDescription = "Цена зависит от категории кресла.";
    } else {
        priceText = to_string(total) + " ₽";
        priceDescription = "Выбрано мест: " + to_string(selected.size());
        priceDescription += ". Итоговая стоимость.";
    }

    string midnightNote;
    if (minute < 6 * 60) {
        midnightNote =
            makeNote("Сеанс начинается после полуночи, в ночь на " + dateLabel(date) + ".");
    }

    string html = readTemplate("session.html");
    fillMovie(html, cinema.movies[movieId], movieId);
    setValue(html, "DATE", date);
    setValue(html, "DATE_LABEL", dateLabel(date));
    setValue(html, "MIN_DATE", dates.front());
    setValue(html, "MAX_DATE", dates.back());
    setValue(html, "MINUTE", to_string(minute));
    setValue(html, "TIME", timeLabel(minute));
    setValue(html, "TIME_OPTIONS", makeTimeOptions(times, minute));
    setValue(html, "SCHEDULE_NOTE", scheduleNote);
    setValue(html, "CATEGORY_PRICES", makeCategories(sessionPrice));
    setValue(html, "SEATS", makeSeats(cinema, movieId, minute, date, sessionPrice, selected));
    setValue(html, "NIGHT_LABEL", nightLabel(minute));
    setValue(html, "PRICE_TEXT", priceText);
    setValue(html, "PRICE_DESCRIPTION", priceDescription);
    setValue(html, "MIDNIGHT_NOTE", midnightNote);
    setValue(html, "VISITOR_NAME", escapeHtml(getField(form, "name")));
    setValue(html, "BOOKING_DISABLED", availablePrice == -1 ? "disabled" : "");
    return wrapPage(html);
}

static string makeBookingDetails(const Cinema &cinema, const Booking &booking) {
    string seats;

    for (size_t i = 0; i < booking.seats.size(); i++) {
        int seat = booking.seats[i];
        string detail = readTemplate("seat-details.html");
        // деление даёт номер ряда, а остаток — номер кресла в ряду.
        setValue(detail, "ROW", to_string((seat - 1) / 8 + 1));
        setValue(detail, "COLUMN", to_string((seat - 1) % 8 + 1));
        setValue(detail, "CATEGORY_NAME", categoryName(getSeatCategory(seat)));
        // в уже созданной брони показываем сохранённую цену кресла.
        setValue(detail, "PRICE", to_string(booking.prices[i]));
        seats += detail;
    }

    string html = readTemplate("booking-details.html");
    fillMovie(html, cinema.movies[booking.movieId], booking.movieId);
    setValue(html, "VISITOR_NAME", escapeHtml(booking.name));
    setValue(html, "FULL_DATE", dateLabel(booking.date) + "." + booking.date.substr(0, 4));
    setValue(html, "TIME", timeLabel(booking.startMinute));
    setValue(html, "NIGHT_LABEL", nightLabel(booking.startMinute));
    setValue(html, "SEAT_DETAILS", seats);
    setValue(html, "TOTAL", to_string(bookingTotal(booking)));
    setValue(html, "CODE", escapeHtml(booking.code));
    return html;
}
// формируют страницы поиска и просмотра заказа, подтверждения оплаты и билета
string showBooking(const Cinema &cinema, const Form &form) {
    string code = getField(form, "code");
    string result;

    if (!code.empty()) {
        int index = findBooking(cinema, code);
        if (index == -1) {
            result = readTemplate("booking-not-found.html");
        } else {
            const Booking &booking = cinema.bookings[index];
            result = readTemplate("booking-card.html");

            setValue(result, "STATUS_CLASS", booking.paid ? "paid" : "unpaid");
            setValue(result, "STATUS", booking.paid ? "Оплачено" : "Ожидает оплаты");
            // до оплаты показываем форму оплаты, после неё — ссылку на билет.
            string action = readTemplate(booking.paid ? "booking-ticket-link.html" : "booking-pay.html");
            setValue(action, "TOTAL", to_string(bookingTotal(booking)));
            // сначала вставляем форму или ссылку, затем заполняем метку code в этом фрагменте.
            setValue(result, "BOOKING_ACTION", action);
            setValue(result, "CODE", escapeHtml(booking.code));
            setValue(result, "BOOKING_DETAILS", makeBookingDetails(cinema, booking));
        }
    }

    string html = readTemplate("booking.html");
    setValue(html, "CODE", escapeHtml(code));
    setValue(html, "RESULT", result);
    return wrapPage(html);
}

string showTicket(const Cinema &cinema, const Booking &booking) {
    string html = readTemplate("ticket.html");
    setValue(html, "CODE", escapeHtml(booking.code));
    setValue(html, "BOOKING_DETAILS", makeBookingDetails(cinema, booking));
    return wrapPage(html);
}

string showCancellation() {
    return messagePage("Бронирование отменено", "Места снова доступны для выбора.",
                       "Выбрать другой фильм →");
}
