#pragma once

// точка входа для обработки запроса
#include "models.h"

// сервер передаёт сюда запрос и получает ответ для браузера.
HttpResponse handleRequest(Cinema &cinema, const HttpRequest &request);
