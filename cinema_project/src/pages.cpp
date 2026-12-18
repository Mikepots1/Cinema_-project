#include "pages.h"
#include "bookings.h"
#include "cinema.h"
#include "utils.h"

using namespace std;

// В этом файле C++ только подставляет данные. Разметка лежит в templates/.
// static означает: вспомогательная функция используется лишь в этом .cpp.

static string wrapPage(const string &content) {
    string html = readTemplate("layout.html");
    setValue(html, "CONTENT", content);
    return html;
}

static string sessionUrl(int movieId, const string &date, int minute = -1) {
    string url = "/session?movie=" + to_string(movieId) + "&day=" + date;
    if (minute >= 0) {
        url += "&time=" + to_string(minute);
    }
    return url;
}

static void fillMovie(string &html, const Movie &movie, int movieId) {
    setValue(html, "MOVIE_ID", to_string(movieId));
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
    if (compact) {
        return readTemplate("night-mini.html");
    }
    return readTemplate("night-badge.html");
}

static string makeDateTab(const string &url, const string &label, bool active) {
    string html = readTemplate("date-tab.html");
    setValue(html, "URL", escapeHtml(url));
    setValue(html, "LABEL", escapeHtml(label));

    string activeClass;
    if (active) {
        activeClass = "active";
    }
    setValue(html, "ACTIVE_CLASS", activeClass);
    return html;
}

static string makeNote(const string &text) {
    string html = readTemplate("note.html");
    setValue(html, "TEXT", escapeHtml(text));
    return html;
}

string showMessage(const string &message) {
    string html = readTemplate("message.html");
    setValue(html, "HEADING", "Проверь данные");
    setValue(html, "MESSAGE", escapeHtml(message));
    setValue(html, "BUTTON_TEXT", "Вернуться к афише →");
    return wrapPage(html);
}

static string makeTimeChips(const Cinema &cinema, int movieId, const string &date, bool onlyNight) {
    vector<SessionTime> times = getSessions(cinema, movieId, date);
    string result;

    for (const SessionTime &session : times) {
        if (onlyNight && !isNight(session.minute)) {
            continue;
        }

        int price = getAvailablePrice(cinema, movieId, session.minute, date);
        string chip;
        if (price == -1) {
            chip = readTemplate("sold-out-chip.html");
        } else {
            chip = readTemplate("time-chip.html");
            setValue(chip, "URL", escapeHtml(sessionUrl(movieId, date, session.minute)));
            setValue(chip, "PRICE", to_string(price));
        }

        setValue(chip, "TIME", timeLabel(session.minute));
        setValue(chip, "NIGHT_LABEL", nightLabel(session.minute, true));
        result += chip;
    }

    return result;
}

static string makeFilmCard(const Cinema &cinema, int movieId, const string &date, bool onlyNight) {
    vector<SessionTime> times = getSessions(cinema, movieId, date);
    int minute = firstSession(times, onlyNight);
    string html = readTemplate("film-card.html");

    fillMovie(html, cinema.movies[movieId], movieId);
    setValue(html, "SESSION_URL", escapeHtml(sessionUrl(movieId, date, minute)));
    setValue(html, "DATE_LABEL", dateLabel(date));
    setValue(html, "TIME_CHIPS", makeTimeChips(cinema, movieId, date, onlyNight));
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
        cards += makeFilmCard(cinema, movieId, date, onlyNight);
    }

    if (onlyNight) {
        for (int movieId : programme) {
            if (hasNightSession(getSessions(cinema, movieId, date))) {
                featuredMovie = movieId;
                break;
            }
        }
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

    string checked;
    if (onlyNight) {
        checked = "checked";
    }
    setValue(html, "NIGHT_CHECKED", checked);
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
        string selected;
        string nightText;

        if (session.minute == selectedMinute) {
            selected = "selected";
        }
        if (isNight(session.minute)) {
            nightText = " · Ночной";
        }

        setValue(html, "MINUTE", to_string(session.minute));
        setValue(html, "TIME", timeLabel(session.minute));
        setValue(html, "SELECTED", selected);
        setValue(html, "NIGHT_TEXT", nightText);
        result += html;
    }

    return result;
}

static string makeCategories(const Cinema &cinema, int movieId, int minute, const string &date) {
    string result;
    int basePrice = getBasePrice(cinema, movieId, minute, date);

    for (int category = 0; category < 3; category++) {
        string html = readTemplate("category.html");
        setValue(html, "CATEGORY", to_string(category));
        setValue(html, "CATEGORY_NAME", categoryName(category));
        setValue(html, "DESCRIPTION", categoryDescription(category));
        setValue(html, "PRICE", to_string(basePrice + category * 150));
        setValue(html, "ICON", readTemplate("chair-" + to_string(category) + ".svg"));
        result += html;
    }

    return result;
}

static string makeSeats(const Cinema &cinema, int movieId, int minute, const string &date,
                        const vector<int> &selected) {
    string result;

    for (int row = 1; row <= 6; row++) {
        string rowLabel = readTemplate("row-label.html");
        setValue(rowLabel, "ROW", to_string(row));
        result += rowLabel;

        for (int column = 1; column <= 8; column++) {
            int seat = (row - 1) * 8 + column;
            int category = getSeatCategory(seat);
            int price = getSeatPrice(cinema, movieId, minute, date, seat);
            bool occupied = isOccupied(cinema, movieId, minute, date, seat);

            string description = "Ряд " + to_string(row) + ", место " + to_string(column);
            description += " · " + categoryName(category) + " · " + to_string(price) + " ₽";

            string takenClass;
            string inputState;
            if (occupied) {
                takenClass = "taken";
                inputState = "disabled";
            } else if (containsNumber(selected, seat)) {
                inputState = "checked";
            }

            string html = readTemplate("seat.html");
            setValue(html, "CATEGORY", to_string(category));
            setValue(html, "TAKEN_CLASS", takenClass);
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
    string scheduleNote;
    if (!validSession(cinema, movieId, minute, date)) {
        minute = times.front().minute;
        scheduleNote = makeNote("На выбранную дату другое расписание. "
                                "Выбери подходящее время из списка.");
    }

    vector<int> selected = getSelectedSeats(form);
    int total = 0;
    for (int seat : selected) {
        total += getSeatPrice(cinema, movieId, minute, date, seat);
    }

    int availablePrice = getAvailablePrice(cinema, movieId, minute, date);
    string priceText;
    string priceDescription;
    if (selected.empty()) {
        priceText = "Мест нет";
        if (availablePrice != -1) {
            priceText = "от " + to_string(availablePrice) + " ₽";
        }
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

    string disabled;
    if (availablePrice == -1) {
        disabled = "disabled";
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
    setValue(html, "CATEGORY_PRICES", makeCategories(cinema, movieId, minute, date));
    setValue(html, "SEATS", makeSeats(cinema, movieId, minute, date, selected));
    setValue(html, "NIGHT_LABEL", nightLabel(minute));
    setValue(html, "PRICE_TEXT", priceText);
    setValue(html, "PRICE_DESCRIPTION", priceDescription);
    setValue(html, "MIDNIGHT_NOTE", midnightNote);
    setValue(html, "VISITOR_NAME", escapeHtml(getField(form, "name")));
    setValue(html, "BOOKING_DISABLED", disabled);
    return wrapPage(html);
}

static string makeBookingDetails(const Cinema &cinema, const Booking &booking) {
    string seats;

    for (size_t i = 0; i < booking.seats.size(); i++) {
        int seat = booking.seats[i];
        string detail = readTemplate("seat-details.html");
        setValue(detail, "ROW", to_string((seat - 1) / 8 + 1));
        setValue(detail, "COLUMN", to_string((seat - 1) % 8 + 1));
        setValue(detail, "CATEGORY_NAME", categoryName(getSeatCategory(seat)));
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

            if (booking.paid) {
                setValue(result, "STATUS_CLASS", "paid");
                setValue(result, "STATUS", "Оплачено");
                setValue(result, "ACTION_URL", "/ticket?code=" + booking.code);
                setValue(result, "ACTION_TEXT", "Открыть электронный билет →");
            } else {
                setValue(result, "STATUS_CLASS", "unpaid");
                setValue(result, "STATUS", "Ожидает оплаты");
                setValue(result, "ACTION_URL", "/payment?code=" + booking.code);
                setValue(result, "ACTION_TEXT", "Перейти к оплате →");
            }

            setValue(result, "CODE", escapeHtml(booking.code));
            setValue(result, "BOOKING_DETAILS", makeBookingDetails(cinema, booking));
        }
    }

    string html = readTemplate("booking.html");
    setValue(html, "CODE", escapeHtml(code));
    setValue(html, "RESULT", result);
    return wrapPage(html);
}

string showPayment(const Cinema &cinema, const Booking &booking) {
    string html = readTemplate("payment.html");
    setValue(html, "CODE", escapeHtml(booking.code));
    setValue(html, "TOTAL", to_string(bookingTotal(booking)));
    setValue(html, "BOOKING_DETAILS", makeBookingDetails(cinema, booking));
    return wrapPage(html);
}

string showTicket(const Cinema &cinema, const Booking &booking) {
    string html = readTemplate("ticket.html");
    setValue(html, "CODE", escapeHtml(booking.code));
    setValue(html, "BOOKING_DETAILS", makeBookingDetails(cinema, booking));
    return wrapPage(html);
}

string showCancellation() {
    string html = readTemplate("message.html");
    setValue(html, "HEADING", "Бронирование отменено");
    setValue(html, "MESSAGE", "Места снова доступны для выбора.");
    setValue(html, "BUTTON_TEXT", "Выбрать другой фильм →");
    return wrapPage(html);
}
