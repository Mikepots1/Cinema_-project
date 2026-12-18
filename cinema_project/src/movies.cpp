#include "cinema.h"

using namespace std;

// Здесь удобно менять название, описание, цену и базовое время сеансов.
// Порядок фильмов не меняем: номера используются в сохранённых бронях.
void addMovies(Cinema &cinema) {
    Movie movie;

    // Фильм 0: Бриллиантовая рука.
    movie.title = "Бриллиантовая рука";
    movie.genre = "Комедия";
    movie.director = "Леонид Гайдай";
    movie.description =
        "Во время круиза Семён Горбунков случайно оказывается в центре операции контрабандистов.";
    movie.posterFile = "movie-0.jpg";
    movie.year = 1968;
    movie.basePrice = 350;
    movie.times = {{555, -50}, {720, 0}, {990, 50}, {1200, 100}, {1395, 50}};
    cinema.movies.push_back(movie);

    // Фильм 1: Иван Васильевич меняет профессию.
    movie.title = "Иван Васильевич меняет профессию";
    movie.genre = "Комедия";
    movie.director = "Леонид Гайдай";
    movie.description =
        "Изобретение Шурика соединяет московскую квартиру с палатами Ивана Грозного.";
    movie.posterFile = "movie-1.jpg";
    movie.year = 1973;
    movie.basePrice = 300;
    movie.times = {{520, -50}, {690, 0}, {900, 50}, {1170, 100}, {1380, 50}};
    cinema.movies.push_back(movie);

    // Фильм 2: Операция «Ы» и другие приключения Шурика.
    movie.title = "Операция «Ы» и другие приключения Шурика";
    movie.genre = "Комедия";
    movie.director = "Леонид Гайдай";
    movie.description = "Три истории о Шурике: стройка, экзамен и неожиданная встреча на складе.";
    movie.posterFile = "movie-2.jpg";
    movie.year = 1965;
    movie.basePrice = 300;
    movie.times = {{30, 50}, {600, -50}, {840, 0}, {1080, 50}, {1280, 100}};
    cinema.movies.push_back(movie);

    // Фильм 3: Кавказская пленница.
    movie.title = "Кавказская пленница";
    movie.genre = "Комедия";
    movie.director = "Леонид Гайдай";
    movie.description =
        "Собирая фольклор на Кавказе, Шурик знакомится с Ниной и узнаёт о её похищении.";
    movie.posterFile = "movie-3.jpg";
    movie.year = 1966;
    movie.basePrice = 300;
    movie.times = {{570, -50}, {785, 0}, {1020, 50}, {1230, 100}, {1410, 50}};
    cinema.movies.push_back(movie);

    // Фильм 4: Джентльмены удачи.
    movie.title = "Джентльмены удачи";
    movie.genre = "Комедия";
    movie.director = "Александр Серый";
    movie.description =
        "Заведующий детским садом оказывается похож на опасного преступника и помогает следствию.";
    movie.posterFile = "movie-4.jpg";
    movie.year = 1971;
    movie.basePrice = 350;
    movie.times = {{60, 50}, {630, -50}, {875, 0}, {1110, 100}, {1320, 50}};
    cinema.movies.push_back(movie);

    // Фильм 5: Служебный роман.
    movie.title = "Служебный роман";
    movie.genre = "Мелодрама · Комедия";
    movie.director = "Эльдар Рязанов";
    movie.description =
        "Знакомство с начальницей меняет жизнь скромного служащего Анатолия Новосельцева.";
    movie.posterFile = "movie-5.jpg";
    movie.year = 1977;
    movie.basePrice = 400;
    movie.times = {{550, -50}, {780, 0}, {1005, 50}, {1215, 100}};
    cinema.movies.push_back(movie);

    // Фильм 6: Москва слезам не верит.
    movie.title = "Москва слезам не верит";
    movie.genre = "Мелодрама";
    movie.director = "Владимир Меньшов";
    movie.description =
        "История трёх подруг, приехавших в Москву в поисках любви, счастья и своего пути.";
    movie.posterFile = "movie-6.jpg";
    movie.year = 1979;
    movie.basePrice = 400;
    movie.times = {{45, 50}, {610, -50}, {850, 0}, {1090, 100}};
    cinema.movies.push_back(movie);

    // Фильм 7: Любовь и голуби.
    movie.title = "Любовь и голуби";
    movie.genre = "Комедия · Мелодрама";
    movie.director = "Владимир Меньшов";
    movie.description = "Поездка Василия Кузякина на курорт становится испытанием для его семьи.";
    movie.posterFile = "movie-7.jpg";
    movie.year = 1984;
    movie.basePrice = 350;
    movie.times = {{585, -50}, {800, 0}, {1040, 50}, {1250, 100}, {1425, 50}};
    cinema.movies.push_back(movie);

    // Фильм 8: Ирония судьбы, или С лёгким паром!.
    movie.title = "Ирония судьбы, или С лёгким паром!";
    movie.genre = "Мелодрама · Комедия";
    movie.director = "Эльдар Рязанов";
    movie.description =
        "Новогодняя поездка в другой город приводит Женю Лукашина в удивительно знакомую квартиру.";
    movie.posterFile = "movie-8.jpg";
    movie.year = 1975;
    movie.basePrice = 400;
    movie.times = {{50, 50}, {560, -50}, {810, 0}, {1110, 100}};
    cinema.movies.push_back(movie);

    // Фильм 9: Девчата.
    movie.title = "Девчата";
    movie.genre = "Комедия · Мелодрама";
    movie.director = "Юрий Чулюкин";
    movie.description =
        "Молодая повариха Тося приезжает в посёлок лесорубов и встречает свою первую любовь.";
    movie.posterFile = "movie-9.jpg";
    movie.year = 1961;
    movie.basePrice = 300;
    movie.times = {{540, -50}, {755, 0}, {980, 50}, {1205, 100}, {1385, 50}};
    cinema.movies.push_back(movie);

    // Фильм 10: Берегись автомобиля.
    movie.title = "Берегись автомобиля";
    movie.genre = "Комедия · Детектив";
    movie.director = "Эльдар Рязанов";
    movie.description = "Страховой агент Юрий Деточкин угоняет машины у нечестных владельцев ради "
                        "помощи детским домам.";
    movie.posterFile = "movie-10.jpg";
    movie.year = 1966;
    movie.basePrice = 350;
    movie.times = {{75, 50}, {650, -50}, {895, 0}, {1130, 100}, {1325, 50}};
    cinema.movies.push_back(movie);

    // Фильм 11: Карнавальная ночь.
    movie.title = "Карнавальная ночь";
    movie.genre = "Музыкальная комедия";
    movie.director = "Эльдар Рязанов";
    movie.description =
        "Молодые сотрудники дома культуры готовят новогодний праздник вопреки планам директора.";
    movie.posterFile = "movie-11.jpg";
    movie.year = 1956;
    movie.basePrice = 300;
    movie.times = {{510, -50}, {705, 0}, {930, 50}, {1155, 100}, {1365, 50}};
    cinema.movies.push_back(movie);
}
