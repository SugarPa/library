#include "PrintedBook.h"
#include "InvalidDataException.h"
#include <iostream>
#include <format>

PrintedBook::PrintedBook(int id, const std::string& title, const std::string& publisher, int year, unsigned short copies, int pages)
    : Book(id, title, publisher, year, copies), page_count(pages) {
    if (pages <= 0) {
        throw InvalidDataException(std::format("количество страниц должно быть положительным ({})", pages));
    }
}

int PrintedBook::get_page_count() const {
    return page_count;
}

std::string PrintedBook::get_type_name() const {
    return "Печатная книга";
}

void PrintedBook::print_info() const {
    Book::print_info();
    std::cout << ", Тип: " << get_type_name() << ", Страниц: " << page_count;
}

double PrintedBook::get_specific_value() const {
    return calculate_weight_grams();
}

double PrintedBook::calculate_weight_grams() const {
    return page_count * 5.5;
}

void PrintedBook::save_to_file(std::ostream& os) const {
    Book::save_to_file(os);
    os << page_count << '\n';
    if (os.fail()) {
        throw InvalidOperationException("ошибка записи данных печатной книги");
    }
}

void PrintedBook::load_from_file(std::istream& is) {
    Book::load_from_file(is);
    int pages = 0;
    if (!(is >> pages)) {
        throw InvalidDataException("ошибка чтения количества страниц печатной книги");
    }
    if (pages <= 0 || pages > 20000) {
        throw LimitExceededException(std::format("некорректное количество страниц в файле: {}", pages));
    }
    page_count = pages;
}