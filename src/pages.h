#pragma once

#include "models.h"

// функции возвращают готовый html, который маршруты отправляют в ответе.
std::string showMessage(const std::string &message);
std::string showHome(const Cinema &cinema, const Form &form);
std::string showSession(const Cinema &cinema, const Form &form);
std::string showBooking(const Cinema &cinema, const Form &form);
std::string showTicket(const Cinema &cinema, const Booking &booking);
std::string showCancellation();
