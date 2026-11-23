#include "AudioBook.h"
#include "InvalidDataException.h"
#include <iostream>
#include <format>

AudioBook::AudioBook(int id, const std::string& title, const std::string& publisher, int year, unsigned short copies, int duration, const std::string& narrator)
    : Book(id, title, publisher, year, copies), duration_minutes(duration), narrator(narrator) {
    if (duration <= 0) {
        throw InvalidDataException(std::format("длительность аудиокниги должна быть больше 0 минут ({})", duration));
    }
    if (narrator.empty()) {
        throw InvalidDataException("имя чтеца не может быть пустым");
    }
}

int AudioBook::get_duration_minutes() const {
    return duration_minutes;
}

std::string AudioBook::get_narrator() const {
    return narrator;
}

std::string AudioBook::get_type_name() const {
    return "Аудиокнига";
}

void AudioBook::print_info() const {
    Book::print_info();
    std::cout << ", Тип: " << get_type_name() << ", Длительность: " << duration_minutes
        << " мин., Чтец: " << narrator;
}

double AudioBook::get_specific_value() const {
    return static_cast<double>(duration_minutes);
}

std::string AudioBook::duration_formatted() const {
    int hours = duration_minutes / 60;
    int minutes = duration_minutes % 60;
    return std::format("{} ч. {} мин.", hours, minutes);
}