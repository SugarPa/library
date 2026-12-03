#include "Reader.h"

Reader::Reader(const std::string& name, const std::string& library_card, int borrowed_book_id, bool has_book)
    : name(name), library_card(library_card), borrowed_book_id(borrowed_book_id), has_book(has_book) {
    if (name.empty()) {
        throw InvalidDataException("имя читателя не может быть пустым");
    }
    if (library_card.empty()) {
        throw InvalidDataException("номер читательского билета не может быть пустым");
    }
    if (has_book && borrowed_book_id <= 0) {
        throw InvalidDataException(std::format("некорректный ID выданной книги ({}) при активной выдаче", borrowed_book_id));
    }
}

std::string Reader::get_name() const {
    return name;
}

std::string Reader::get_library_card() const {
    return library_card;
}

int Reader::get_borrowed_book_id() const {
    return borrowed_book_id;
}

bool Reader::get_has_book() const {
    return has_book;
}

void Reader::set_name(std::string_view new_name) {
    if (new_name.empty()) {
        throw InvalidDataException("новое имя читателя не может быть пустым");
    }
    name = new_name;
}

void Reader::set_library_card(std::string_view new_library_card) {
    if (new_library_card.empty()) {
        throw InvalidDataException("новый номер читательского билета не может быть пустым");
    }
    library_card = new_library_card;
}

void Reader::set_borrowed_book_id(int new_id) {
    if (new_id <= 0) {
        throw InvalidDataException(std::format("ID книги должен быть положительным ({})", new_id));
    }
    borrowed_book_id = new_id;
    has_book = true;
}

void Reader::set_has_book(bool status) {
    has_book = status;
    if (!status) {
        borrowed_book_id = 0;
    }
}

void Reader::borrow_book(int book_id) {
    if (book_id <= 0) {
        throw InvalidDataException(std::format("некорректный ID книги для выдачи ({})", book_id));
    }
    if (has_book) {
        throw LimitExceededException(std::format(
            "читатель {} ({}) уже имеет книгу ID={} на руках", name, library_card, borrowed_book_id));
    }
    borrowed_book_id = book_id;
    has_book = true;
}

bool Reader::return_book() {
    if (!has_book) {
        throw InvalidOperationException(std::format(
            "у читателя {} ({}) нет книги на руках для возврата", name, library_card));
    }
    has_book = false;
    borrowed_book_id = 0;
    return true;
}

bool Reader::has_book_now() const {
    return has_book;
}

void Reader::save_to_file(std::ostream& os) const {
    os << name << '\n'
        << library_card << '\n'
        << (has_book ? 1 : 0) << '\n'
        << borrowed_book_id << '\n';
    if (os.fail()) {
        throw InvalidOperationException("ошибка записи данных читателя в поток");
    }
}

void Reader::load_from_file(std::istream& is) {
    std::string new_name;
    std::string new_card;
    int flag = 0;
    int book_id = 0;

    if (!std::getline(is >> std::ws, new_name) || new_name.empty()) {
        throw InvalidDataException("ошибка чтения или пустое имя читателя в файле");
    }
    if (!std::getline(is >> std::ws, new_card) || new_card.empty()) {
        throw InvalidDataException("ошибка чтения или пустой номер билета в файле");
    }
    if (!(is >> flag) || (flag != 0 && flag != 1)) {
        throw InvalidDataException("некорректный флаг наличия книги у читателя в файле");
    }
    if (!(is >> book_id)) {
        throw InvalidDataException("ошибка чтения ID выданной книги читателя в файле");
    }

    bool active = (flag == 1);
    if (active && book_id <= 0) {
        throw InvalidDataException(std::format("некорректный ID книги ({}) при активной выдаче", book_id));
    }
    if (!active) {
        book_id = 0;
    }

    name = new_name;
    library_card = new_card;
    has_book = active;
    borrowed_book_id = book_id;
}