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

void AudioBook::save_to_file(std::ostream& os) const {
    Book::save_to_file(os);
    os << duration_minutes << '\n'
        << narrator << '\n';
    if (os.fail()) {
        throw InvalidOperationException("ошибка записи данных аудиокниги");
    }
}

void AudioBook::load_from_file(std::istream& is) {
    Book::load_from_file(is);
    int duration = 0;
    std::string narr;
    if (!(is >> duration)) {
        throw InvalidDataException("ошибка чтения длительности аудиокниги");
    }
    if (!std::getline(is >> std::ws, narr) || narr.empty()) {
        throw InvalidDataException("ошибка чтения или пустое имя чтеца аудиокниги");
    }
    if (duration <= 0 || duration > 500000) {
        throw LimitExceededException(std::format("некорректная длительность аудиокниги: {}", duration));
    }
    duration_minutes = duration;
    narrator = narr;
}