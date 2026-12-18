#pragma once

#include "models.h"

void loadBookings(Cinema &cinema);
void saveBookings(const Cinema &cinema);
int findBooking(const Cinema &cinema, const std::string &code);
int bookingTotal(const Booking &booking);
Booking makeBooking(const Cinema &cinema, int movieId, int minute, const std::string &date,
                    const std::string &name, const std::vector<int> &seats);
void addBooking(Cinema &cinema, const Booking &booking);
void payBooking(Cinema &cinema, int index);
void cancelBooking(Cinema &cinema, int index);
