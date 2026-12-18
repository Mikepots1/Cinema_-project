#include "server.h"
#include "pages.h"
#include "routes.h"

// Это техническая часть: обмен HTTP-запросами с браузером.
// Логика фильмов, кресел и заказов находится в других файлах.
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <shellapi.h>
using Socket = SOCKET;
const Socket BAD_SOCKET = INVALID_SOCKET;
#else
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using Socket = int;
const Socket BAD_SOCKET = -1;
#endif

#include <cctype>
#include <functional>
#include <iostream>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <thread>

using namespace std;

// Только один поток за раз меняет заказы. Иначе два посетителя могут
// одновременно увидеть кресло свободным и забронировать одно место.
static mutex bookingMutex;

void prepareConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
}

void useProgramFolder() {
#ifdef _WIN32
    // При двойном клике рабочая папка бывает другой. Ищем файлы рядом с .exe.
    char buffer[MAX_PATH];
    if (GetModuleFileNameA(nullptr, buffer, MAX_PATH) != 0) {
        string path = buffer;
        size_t separator = path.find_last_of("/\\");
        if (separator != string::npos) {
            SetCurrentDirectoryA(path.substr(0, separator).c_str());
        }
    }
#endif
}

static void closeSocket(Socket socket) {
#ifdef _WIN32
    closesocket(socket);
#else
    close(socket);
#endif
}

static void setTimeouts(Socket socket) {
    // Пустое соединение браузера не должно оставаться открытым бесконечно.
#ifdef _WIN32
    DWORD timeout = 3000;
    const char *value = reinterpret_cast<const char *>(&timeout);
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, value, sizeof(timeout));
    setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, value, sizeof(timeout));
#else
    timeval timeout = {3, 0};
    setsockopt(socket, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(socket, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
#endif
}

static string lowercase(string text) {
    for (char &symbol : text) {
        symbol = static_cast<char>(tolower(static_cast<unsigned char>(symbol)));
    }
    return text;
}

static bool receiveRequest(Socket socket, HttpRequest &request) {
    string text;
    char buffer[4096];
    size_t headerEnd = string::npos;

    // HTTP-заголовки заканчиваются пустой строкой: \r\n\r\n.
    while (headerEnd == string::npos) {
        if (text.size() >= 32768) {
            return false;
        }

        int received = recv(socket, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            return false;
        }
        text.append(buffer, received);
        headerEnd = text.find("\r\n\r\n");
    }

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

    if (bodyLength > 16384) {
        return false;
    }

    size_t bodyStart = headerEnd + 4;
    while (text.size() < bodyStart + bodyLength) {
        int received = recv(socket, buffer, sizeof(buffer), 0);
        if (received <= 0) {
            return false;
        }
        text.append(buffer, received);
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

static void sendResponse(Socket socket, const HttpResponse &response) {
    string text = "HTTP/1.1 " + to_string(response.status);
    text += " " + statusName(response.status) + "\r\n";
    text += "Content-Type: " + response.contentType + "\r\n";
    text += "Content-Length: " + to_string(response.body.size()) + "\r\n";
    text += "Connection: close\r\n";
    text += "Cache-Control: no-store\r\n";
    text += "X-Content-Type-Options: nosniff\r\n";
    text += "Content-Security-Policy: default-src 'self'; style-src 'self'; ";
    text += "form-action 'self'; frame-ancestors 'none'\r\n";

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
        // Даже если папка templates отсутствует, сервер сможет сообщить об ошибке.
        response.contentType = "text/plain; charset=utf-8";
        response.body = message;
    }
    return response;
}

static void serveClient(Socket socket, Cinema &cinema) {
    try {
        HttpRequest request;
        if (receiveRequest(socket, request)) {
            HttpResponse response;

            {
                // В фигурных скобках доступ к данным заблокирован для других
                // потоков. При выходе из блока lock_guard снимает блокировку.
                lock_guard<mutex> lock(bookingMutex);
                try {
                    response = handleRequest(cinema, request);
                } catch (const invalid_argument &) {
                    response = errorResponse(400, "Некорректные данные формы.");
                } catch (const out_of_range &) {
                    response = errorResponse(400, "Некорректные данные формы.");
                } catch (const exception &error) {
                    cerr << error.what() << '\n';
                    response = errorResponse(500, "Не удалось выполнить действие. "
                                                  "Проверь наличие файлов и доступ к ним.");
                }
            }

            sendResponse(socket, response);
        }
    } catch (const exception &error) {
        cerr << "Ошибка соединения: " << error.what() << '\n';
    }
    closeSocket(socket);
}

int startServer(Cinema &cinema, int port, bool openBrowser) {
#ifdef _WIN32
    WSADATA socketData;
    if (WSAStartup(MAKEWORD(2, 2), &socketData) != 0) {
        cerr << "Не удалось запустить сетевую службу Windows.\n";
        return 1;
    }
#endif

    Socket server = socket(AF_INET, SOCK_STREAM, 0);
    if (server == BAD_SOCKET) {
        cerr << "Не удалось создать сетевое соединение.\n";
        return 1;
    }

    sockaddr_in address = {};
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // Только этот компьютер.
    address.sin_port = htons(static_cast<unsigned short>(port));

    int bindResult = bind(server, reinterpret_cast<sockaddr *>(&address), sizeof(address));
    if (bindResult != 0 || listen(server, 16) != 0) {
        cerr << "Не удалось запустить сайт. Возможно, порт уже занят.\n";
        closeSocket(server);
        return 1;
    }

    string url = "http://127.0.0.1:" + to_string(port);
    cout << "Кинотеатр Солнечный: " << url << '\n';
    cout << "Для остановки нажми Ctrl+C.\n" << flush;

#ifdef _WIN32
    if (openBrowser) {
        ShellExecuteA(nullptr, "open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
#else
    (void)openBrowser;
#endif

    while (true) {
        Socket client = accept(server, nullptr, nullptr);
        if (client == BAD_SOCKET) {
            continue;
        }
        setTimeouts(client);

        try {
            // Каждый браузер обслуживаем отдельно. ref передаёт cinema по ссылке,
            // чтобы у потоков была одна общая таблица броней, а не её копии.
            thread clientThread(serveClient, client, ref(cinema));
            clientThread.detach();
        } catch (const exception &error) {
            closeSocket(client);
            cerr << "Не удалось обработать соединение: " << error.what() << '\n';
        }
    }
}
