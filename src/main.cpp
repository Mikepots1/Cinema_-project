#include "bookings.h"
#include "cinema.h"
#include "server.h"

#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    // чтобы сообщения на русском читались правильно.
    prepareConsole();
    // начинаем поиск шаблонов, постеров и файла броней из папки с cinema.exe.
    useProgramFolder();

    // параметры можно передать при запуске: cinema.exe 8088 --open.
    int port = 8088;
    bool openBrowser = false;

    try {
        if (argc > 1) {
            port = std::stoi(argv[1]);
        }

        // проверяем порт до запуска сервера. код 1 означает ошибку запуска.
        if (port < 1024 || port > 65535) {
            std::cout << "порт от 1024 до 65535.\n";
            return 1;
        }

        // после порта ищем флаг --open. он просит сервер открыть сайт в браузере.
        for (int i = 2; i < argc; i++) {
            if (std::string(argv[i]) == "--open") {
                openBrowser = true;
            }
        }

        // 1. подготовить фильмы. 2. Прочитать заказы. 3. Запустить сайт.
        Cinema cinema;
        addMovies(cinema); // заполняет список фильмов внутри cinema
        loadBookings(cinema); // читает bookings.txt и загружает заказы.

        // сервер получает тот же объект cinema и использует загруженные в него брони.
        return startServer(cinema, port, openBrowser);
    } catch (const std::exception &error) {
        // сюда попадём, если вместо номера порта передали текст.
        std::cerr << "Ошибка запуска: " << error.what() << '\n';
        return 1;
    }
}
