#include "Book.h"
#include <iostream>
#include <format>
#include <limits>
#include <fstream>
#include <sstream>

int Book::current_year_now() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm local_time{};
#ifdef _WIN32
    localtime_s(&local_time, &t);
#else
    localtime_r(&t, &local_time);
#endif
    return local_time.tm_year + 1900;
}

void Book::validate_year(int value) {
    int max_year = current_year_now();
    if (value < 0 || value > max_year) {
        throw InvalidDataException(std::format("год издания {} вне диапазона [0..{}]", value, max_year));
    }
}

Book::Book(int id, const std::string& title, const std::string& publisher, int year, unsigned short copies)
    : title(title), publisher(publisher), id(id), year(year), copies(copies) {
    if (id < 0) {
        throw InvalidDataException(std::format("ID книги не может быть отрицательным ({})", id));
    }
    if (title.empty()) {
        throw InvalidDataException("название книги не может быть пустым");
    }
    if (publisher.empty()) {
        throw InvalidDataException("издательство книги не может быть пустым");
    }
    validate_year(year);
}

void Book::print_info() const {
    std::cout << "ID: " << id
        << ", Название: \"" << title << "\""
        << ", Год: " << year
        << ", Издательство: " << publisher
        << ", Доступно: " << copies << " экз.";
}

std::string Book::get_title() const { return title; }
std::string Book::get_publisher() const { return publisher; }
int Book::get_id() const { return id; }
int Book::get_year() const { return year; }
unsigned short Book::get_copies() const { return copies; }

void Book::set_title(std::string_view new_title) {
    if (new_title.empty()) {
        throw InvalidDataException("новое название книги не может быть пустым");
    }
    title = new_title;
}

void Book::set_publisher(std::string_view new_publisher) {
    if (new_publisher.empty()) {
        throw InvalidDataException("новое издательство книги не может быть пустым");
    }
    publisher = new_publisher;
}

void Book::set_id(int new_id) {
    if (new_id < 0) {
        throw InvalidDataException(std::format("ID книги не может быть отрицательным ({})", new_id));
    }
    id = new_id;
}

void Book::set_year(int new_year) {
    validate_year(new_year);
    year = new_year;
}

void Book::set_copies(unsigned short new_copies) {
    copies = new_copies;
}

bool Book::is_available() const { return copies > 0; }

bool Book::borrow() {
    if (copies == 0) {
        throw LimitExceededException(std::format("нет доступных экземпляров книги \"{}\" (ID={})", title, id));
    }
    copies--;
    return true;
}

void Book::return_copy() {
    if (copies == std::numeric_limits<unsigned short>::max()) {
        throw LimitExceededException(std::format("достигнут максимум экземпляров для книги \"{}\" (ID={})", title, id));
    }
    copies++;
}

void Book::save_to_file(std::ostream& os) const {
    os << id << '\n'
        << title << '\n'
        << publisher << '\n'
        << year << '\n'
        << copies << '\n';
    if (os.fail()) {
        throw InvalidOperationException("ошибка записи базовых данных книги в поток");
    }
}

void Book::load_from_file(std::istream& is) {
    int new_id = 0;
    std::string new_title;
    std::string new_publisher;
    int new_year = 0;
    unsigned short new_copies = 0;

    if (!(is >> new_id)) {
        throw InvalidDataException("ошибка чтения ID книги из файла");
    }
    if (!std::getline(is >> std::ws, new_title) || new_title.empty()) {
        throw InvalidDataException("ошибка чтения или пустое название книги в файле");
    }
    if (!std::getline(is >> std::ws, new_publisher) || new_publisher.empty()) {
        throw InvalidDataException("ошибка чтения или пустое издательство книги в файле");
    }
    if (!(is >> new_year)) {
        throw InvalidDataException("ошибка чтения года издания книги из файла");
    }
    if (!(is >> new_copies)) {
        throw InvalidDataException("ошибка чтения количества экземпляров книги из файла");
    }

    if (new_id <= 0) {
        throw InvalidDataException(std::format("некорректный ID книги в файле: {}", new_id));
    }
    validate_year(new_year);

    id = new_id;
    title = new_title;
    publisher = new_publisher;
    year = new_year;
    copies = new_copies;
}
