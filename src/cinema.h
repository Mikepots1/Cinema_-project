#pragma once

#include "models.h"

// функции расписания, расчёта цены и проверки мест
void addMovies(Cinema &cinema);
bool validMovie(const Cinema &cinema, int movieId);

// программа из пяти фильмов и время их показов на конкретную дату.
std::vector<int> getDailyMovies(const std::string &date);
bool moviePlaysOn(const Cinema &cinema, int movieId, const std::string &date);
std::vector<SessionTime> getSessions(const Cinema &cinema, int movieId, const std::string &date);
bool validSession(const Cinema &cinema, int movieId, int minute, const std::string &date);
bool hasNightSession(const std::vector<SessionTime> &times);
int firstSession(const std::vector<SessionTime> &times, bool onlyNight);

// стоимость и категории кресел.
int getBasePrice(const Cinema &cinema, int movieId, int minute, const std::string &date);
int getSeatCategory(int seat);
std::string categoryName(int category);
std::string categoryDescription(int category);
// готовый тариф сеанса передаём вместе с номером категории от 0 до 2.
int getSeatPrice(int sessionPrice, int category);
bool isOccupied(const Cinema &cinema, int movieId, int minute, const std::string &date, int seat);
int getAvailablePrice(const Cinema &cinema, int movieId, int minute, const std::string &date,
                      int sessionPrice);
