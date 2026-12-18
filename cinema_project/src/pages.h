#pragma once

#include "models.h"

std::string showMessage(const std::string &message);
std::string showHome(const Cinema &cinema, const Form &form);
std::string showSession(const Cinema &cinema, const Form &form);
std::string showBooking(const Cinema &cinema, const Form &form);
std::string showPayment(const Cinema &cinema, const Booking &booking);
std::string showTicket(const Cinema &cinema, const Booking &booking);
std::string showCancellation();
