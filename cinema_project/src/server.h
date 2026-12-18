#pragma once

#include "models.h"

// Платформенные детали работы с браузером и сетью находятся только в server.cpp.
void prepareConsole();
void useProgramFolder();
int startServer(Cinema &cinema, int port, bool openBrowser);
