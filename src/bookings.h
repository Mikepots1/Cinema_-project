#pragma once 

#include "models.h" 

// какие действия можно выполнять с заказом
void loadBookings(Cinema &cinema); // читает сохранённые брони из файла и добавляет их в cinema.bookings.
int findBooking(const Cinema &cinema, const std::string &code); // ищет бронь по коду 
int bookingTotal(const Booking &booking); // складывает сохранённые цены всех кресел в заказе.
Booking makeBooking(const Cinema &cinema, int movieId, int minute, const std::string &date, // получает фильм, время и дату сеанса.
                    const std::string &name, const std::vector<int> &seats); // получает имя и номера кресел, возвращает готовый объект Booking.

// эти три операции меняют общий список и сохраняют результат в файл.
void addBooking(Cinema &cinema, const Booking &booking); // добавляет готовую бронь в общий список 
void payBooking(Cinema &cinema, int index); // отмечает бронь по указанному индексу как оплаченную 
void cancelBooking(Cinema &cinema, int index); // удаляет бронь по указанному индексу и сохраняет список, освобождая её кресла.