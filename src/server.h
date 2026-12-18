#pragma once

#include "models.h"

void prepareConsole();
void useProgramFolder();
// получает каталог и брони по ссылке. под windows флаг openBrowser открывает сайт после запуска.
int startServer(Cinema &cinema, int port, bool openBrowser);
