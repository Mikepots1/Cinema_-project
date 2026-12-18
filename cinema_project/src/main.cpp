#include "bookings.h"
#include "cinema.h"
#include "server.h"

#include <iostream>
#include <string>

int main(int argc, char *argv[]) {
    prepareConsole();
    useProgramFolder();

    // Параметры можно передать при запуске: cinema.exe 8088 --open.
    int port = 8088;
    bool openBrowser = false;

    try {
        if (argc > 1) {
            port = std::stoi(argv[1]);
        }

        if (port < 1024 || port > 65535) {
            std::cout << "Укажи порт от 1024 до 65535.\n";
            return 1;
        }

        for (int i = 2; i < argc; i++) {
            if (std::string(argv[i]) == "--open") {
                openBrowser = true;
            }
        }

        // 1. Подготовить фильмы. 2. Прочитать заказы. 3. Запустить сайт.
        Cinema cinema;
        addMovies(cinema);
        loadBookings(cinema);

        return startServer(cinema, port, openBrowser);
    } catch (const std::exception &error) {
        std::cerr << "Ошибка запуска: " << error.what() << '\n';
        return 1;
    }
}
