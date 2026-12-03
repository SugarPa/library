#pragma once
#include "InvalidDataException.h"
#include "LimitExceededException.h"
#include "InvalidOperationException.h"
#include <iostream>
#include <string>
#include <string_view>
#include <limits>
#include <chrono>
#include <ctime>
#include <compare>
#include <format>

class Book {
private:
    std::string title;
    std::string publisher;
    int id;
    int year;
    unsigned short copies;

    static int current_year_now();
    static void validate_year(int value);

protected:
    Book() : id(0), year(0), copies(0) {}
    Book(int id, const std::string& title, const std::string& publisher, int year, unsigned short copies);

public:
    virtual ~Book() = default;
    virtual std::string get_type_name() const = 0;
    virtual void print_info() const;
    virtual double get_specific_value() const = 0;
    virtual void save_to_file(std::ostream& os) const;
    virtual void load_from_file(std::istream& is);

    std::string get_title() const;
    std::string get_publisher() const;
    int get_id() const;
    int get_year() const;
    unsigned short get_copies() const;

    void set_title(std::string_view new_title);
    void set_publisher(std::string_view new_publisher);
    void set_id(int new_id);
    void set_year(int new_year);
    void set_copies(unsigned short new_copies);

    bool is_available() const;
    bool borrow();
    void return_copy();

    bool operator==(const Book& other) const {
        return id == other.id;
    }
    auto operator<=>(const Book& other) const {
        return year <=> other.year;
    }

    friend std::ostream& operator<<(std::ostream& os, const Book& book) {
        book.print_info();
        return os;
    }

    friend std::istream& operator>>(std::istream& is, Book& book) {
        if (is.peek() == '\n') {
            is.ignore();
        }

        std::cout << "\nВвод общих данных книги" << std::endl;

        std::cout << "Введите название: ";
        std::getline(is >> std::ws, book.title);
        if (book.title.empty()) {
            throw InvalidDataException("название книги не может быть пустым");
        }

        std::cout << "Введите издательство: ";
        std::getline(is, book.publisher);
        if (book.publisher.empty()) {
            book.publisher = "Неизвестно";
        }

        int max_year = current_year_now();
        std::cout << "Введите год издания (0-" << max_year << "): ";
        if (!(is >> book.year)) {
            is.clear();
            is.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректный ввод года издания");
        }
        validate_year(book.year);

        std::cout << "Введите количество экземпляров: ";
        if (!(is >> book.copies)) {
            is.clear();
            is.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректное количество экземпляров");
        }

        return is;
    }
};