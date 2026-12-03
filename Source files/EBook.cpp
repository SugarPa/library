#include "EBook.h"
#include "InvalidDataException.h"
#include <iostream>
#include <format>

EBook::EBook(int id, const std::string& title, const std::string& publisher, int year, unsigned short copies, double size, const std::string& fmt)
    : Book(id, title, publisher, year, copies), file_size_mb(size), format(fmt) {
    if (size <= 0.0) {
        throw InvalidDataException(std::format("размер файла электронной книги должен быть больше 0 ({})", size));
    }
    if (fmt.empty()) {
        throw InvalidDataException("формат электронной книги не может быть пустым");
    }
}

double EBook::get_file_size_mb() const {
    return file_size_mb;
}

std::string EBook::get_format() const {
    return format;
}

std::string EBook::get_type_name() const {
    return "Электронная книга";
}

void EBook::print_info() const {
    Book::print_info();
    std::cout << ", Тип: " << get_type_name() << ", Формат: " << format << ", Размер: " << file_size_mb << " MB";
}

double EBook::get_specific_value() const {
    return file_size_mb;
}

double EBook::calculate_download_time(double speed_mbps) const {
    if (speed_mbps <= 0.0) {
        throw InvalidDataException(std::format("скорость скачивания должна быть больше 0 Мбит/с (передано {})", speed_mbps));
    }
    return (file_size_mb * 8.0) / speed_mbps;
}

void EBook::save_to_file(std::ostream& os) const {
    Book::save_to_file(os);
    os << file_size_mb << '\n'
        << format << '\n';
    if (os.fail()) {
        throw InvalidOperationException("ошибка записи данных электронной книги");
    }
}

void EBook::load_from_file(std::istream& is) {
    Book::load_from_file(is);
    double size = 0.0;
    std::string fmt;
    if (!(is >> size)) {
        throw InvalidDataException("ошибка чтения размера файла электронной книги");
    }
    if (!std::getline(is >> std::ws, fmt) || fmt.empty()) {
        throw InvalidDataException("ошибка чтения или пустой формат электронной книги");
    }
    if (size <= 0.0 || size > 100000.0) {
        throw LimitExceededException(std::format("некорректный размер файла электронной книги: {}", size));
    }
    file_size_mb = size;
    format = fmt;
}