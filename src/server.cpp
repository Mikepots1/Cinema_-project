#include "server.h"
#include "pages.h"
#include "routes.h"

// это техническая часть: обмен HTTP-запросами с браузером.
// логика фильмов, кресел и заказов находится в других файлах.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <shellapi.h>

#include <cctype>
#include <functional>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace std;

// только один поток за раз меняет заказы. Иначе два посетителя могут
// одновременно увидеть кресло свободным и забронировать одно место.
static mutex bookingMutex;

void prepareConsole() {
    SetConsoleOutputCP(CP_UTF8);
}

void useProgramFolder() {
    // при двойном клике рабочая папка бывает другой. Ищем файлы рядом с .exe.
    char buffer[MAX_PATH];
    if (GetModuleFileNameA(nullptr, buffer, MAX_PATH) != 0) {
        string path = buffer;
        size_t separator = path.find_last_of("/\\");
        if (separator != string::npos) {
            SetCurrentDirectoryA(path.substr(0, separator).c_str());
        }
    }
}

static void setTimeouts(SOCKET socket) {
    // пустое соединение браузера не должно оставаться открытым бесконечно.
    DWORD timeout = 3000;
    const char *value = reinterpret_cast<const char *>(&timeout);
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, value, sizeof(timeout));
    setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, value, sizeof(timeout));
}

static string lowercase(string text) {
    for (char &symbol : text) {
        symbol = static_cast<char>(tolower(static_cast<unsigned char>(symbol)));
    }
    return text;
}

static bool readChunk(SOCKET socket, string &text) {
    char buffer[4096];
    int received = recv(socket, buffer, sizeof(buffer), 0);
    if (received <= 0) {
        return false;
    }
    text.append(buffer, received);
    return true;
}

static bool receiveRequest(SOCKET socket, HttpRequest &request) {
    string text;
    size_t headerEnd = string::npos;

    // http-заголовки заканчиваются пустой строкой: \r\n\r\n.
    while (headerEnd == string::npos) {
        if (text.size() >= 32768 || !readChunk(socket, text)) {
            return false;
        }
        headerEnd = text.find("\r\n\r\n");
    }

    // из первой строки запроса берём метод и адрес, из заголовков — длину тела.
    istringstream headers(text.substr(0, headerEnd));
    string version;
    headers >> request.method >> request.target >> version;
    if (request.method.empty() || request.target.empty()) {
        return false;
    }

    string line;
    getline(headers, line);
    size_t bodyLength = 0;

    while (getline(headers, line)) {
        size_t separator = line.find(':');
        if (separator == string::npos) {
            continue;
        }

        string name = lowercase(line.substr(0, separator));
        if (name == "content-length") {
            try {
                bodyLength = stoul(line.substr(separator + 1));
            } catch (...) {
                return false;
            }
        }
    }

    // ограничиваем объём тела, которое сервер готов прочитать.
    if (bodyLength > 16384) {
        return false;
    }

    size_t bodyStart = headerEnd + 4;
    // запрос может прийти частями, поэтому дочитываем тело по content-length.
    while (text.size() < bodyStart + bodyLength) {
        if (!readChunk(socket, text)) {
            return false;
        }
    }

    request.body = text.substr(bodyStart, bodyLength);
    return true;
}

static string statusName(int status) {
    switch (status) {
    case 200:
        return "OK";
    case 303:
        return "See Other";
    case 400:
        return "Bad Request";
    case 404:
        return "Not Found";
    case 409:
        return "Conflict";
    default:
        return "Internal Server Error";
    }
}

static void sendResponse(SOCKET socket, const HttpResponse &response) {
    string text = "HTTP/1.1 " + to_string(response.status) + " " + statusName(response.status) + "\r\n";
    text += "Content-Type: " + response.contentType + "\r\n";
    text += "Content-Length: " + to_string(response.body.size()) + "\r\n";
    text += "Connection: close\r\n"
            "Cache-Control: no-store\r\n"
            "X-Content-Type-Options: nosniff\r\n"
            "Content-Security-Policy: default-src 'self'; style-src 'self'; "
            "form-action 'self'; frame-ancestors 'none'\r\n";

    // при перенаправлении заголовок location сообщает браузеру, куда перейти.
    if (!response.redirectTo.empty()) {
        text += "Location: " + response.redirectTo + "\r\n";
    }
    text += "\r\n" + response.body;

    // send может передать не весь ответ за один вызов.
    size_t sent = 0;
    while (sent < text.size()) {
        int part = send(socket, text.data() + sent, static_cast<int>(text.size() - sent), 0);
        if (part <= 0) {
            break;
        }
        sent += part;
    }
}

static HttpResponse errorResponse(int status, const string &message) {
    HttpResponse response;
    response.status = status;
    try {
        response.body = showMessage(message);
    } catch (...) {
        // даже если папка templates отсутствует, сервер сможет сообщить об ошибке.
        response.contentType = "text/plain; charset=utf-8";
        response.body = message;
    }
    return response;
}

static HttpResponse processRequest(Cinema &cinema, const HttpRequest &request) {
    try {
        // в фигурных скобках доступ к данным заблокирован для других
        // потоков. При выходе из блока lock_guard снимает блокировку.
        // проверку места и сохранение нельзя разнести по двум блокировкам.
        lock_guard<mutex> lock(bookingMutex);
        return handleRequest(cinema, request);
    } catch (const invalid_argument &) {
        return errorResponse(400, "Некорректные данные формы.");
    } catch (const out_of_range &) {
        return errorResponse(400, "Некорректные данные формы.");
    } catch (const exception &error) {
        cerr << error.what() << '\n';
        return errorResponse(500, "Не удалось выполнить действие. Проверь наличие файлов и доступ к ним.");
    }
}

static void serveClient(SOCKET socket, Cinema &cinema) {
    try {
        HttpRequest request;
        if (receiveRequest(socket, request)) {
            // processRequest обрабатывает запрос под блокировкой. сам ответ отправляется позже.
            HttpResponse response = processRequest(cinema, request);
            sendResponse(socket, response);
        }
    } catch (const exception &error) {
        cerr << "Ошибка соединения: " << error.what() << '\n';
    }
    closesocket(socket);
}

int startServer(Cinema &cinema, int port, bool openBrowser) {
    WSADATA socketData;
    if (WSAStartup(MAKEWORD(2, 2), &socketData) != 0) {
        cerr << "Не удалось запустить сетевую службу Windows.\n";
        return 1;
    }

    SOCKET server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == INVALID_SOCKET) {
        cerr << "Не удалось создать сетевое соединение.\n";
        return 1;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // только этот компьютер.
    address.sin_port = htons(static_cast<unsigned short>(port));

    // bind закрепляет адрес и порт за сокетом, listen включает ожидание подключений.
    int bindResult = ::bind(server, reinterpret_cast<sockaddr *>(&address), sizeof(address));
    if (bindResult != 0 || listen(server, 16) != 0) {
        cerr << "Не удалось запустить сайт. Возможно, порт уже занят.\n";
        closesocket(server);
        return 1;
    }

    string url = "http://127.0.0.1:" + to_string(port);
    cout << "Кинотеатр Солнечный: " << url << '\n';
    cout << "Для остановки нажми Ctrl+C.\n" << flush;

    if (openBrowser) {
        ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }

    while (true) {
        SOCKET client = accept(server, nullptr, nullptr);
        if (client == INVALID_SOCKET) {
            continue;
        }
        setTimeouts(client);

        try {
            // каждый браузер обслуживаем отдельно. ref передаёт cinema по ссылке,
            // чтобы у потоков была одна общая таблица броней, а не её копии.
            thread clientThread(serveClient, client, ref(cinema));
            clientThread.detach();
        } catch (const exception &error) {
            closesocket(client);
            cerr << "Не удалось обработать соединение: " << error.what() << '\n';
        }
    }
}
