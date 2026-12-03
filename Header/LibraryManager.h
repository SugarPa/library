#pragma once
#include "Book.h"
#include "Reader.h"
#include "Collection.h"
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <cstddef>

class LibraryManager {
private:
    Collection<std::unique_ptr<Book>> books;
    Collection<Reader> readers;
    mutable Collection<std::string> operation_log;
    int next_book_id = 1;
    std::string log_file_path = "journal.log";

    static std::string current_timestamp();
    static std::string format_log_entry(std::string_view level, std::string_view entry);
    void append_to_external_log(const std::string& formatted_entry) const;
    void log_operation(const std::string& entry, std::string_view level = "INFO") const;

public:
    LibraryManager();

    void set_log_file_path(std::string_view path);
    std::string get_log_file_path() const;
    void show_recent_logs(std::size_t count) const;
    void clear_external_log();

    void add_book(std::unique_ptr<Book> book);
    void add_book_from_console();
    void show_all_books() const;
    void remove_book(const Book& book);
    void remove_book_by_id(int book_id);

    void add_reader(const Reader& reader);
    void add_reader_from_console();
    void show_all_readers() const;
    void edit_reader(const std::string& library_card);
    void remove_reader_by_card(const std::string& library_card);

    bool borrow_book(const std::string& library_card, int book_id);
    bool return_book(const std::string& library_card);

    Book* find_book_by_id(int id);
    const Book* find_book_by_id(int id) const;
    Book* find_book_by_title(std::string_view title);
    const Book* find_book_by_title(std::string_view title) const;

    Reader* find_reader_by_card(const std::string& library_card);
    const Reader* find_reader_by_card(const std::string& library_card) const;

    std::vector<const Book*> find_books_from_year(int min_year) const;
    std::vector<const Reader*> find_readers_with_books(bool has_book) const;
    std::vector<const Reader*> find_readers_by_name(std::string_view name) const;
    std::vector<const Reader*> find_readers_by_borrowed_book_id(int book_id) const;

    void sort_books_by_year();
    const Book* get_oldest_book() const;
    std::size_t restock_available_books(unsigned short add_copies);
    void show_detailed_inf() const;
    void clear_all_data();

    std::size_t get_books_count() const noexcept;
    std::size_t get_readers_count() const noexcept;
    std::size_t get_total_copies() const noexcept;
    std::size_t get_readers_with_book_count() const noexcept;

    LibraryManager& operator+=(std::unique_ptr<Book> book);
    LibraryManager& operator+=(const Reader& reader);

    void show_operation_log() const;

    void save_state_to_file(const std::string& filename = "library_state.txt") const;
    void load_state_from_file(const std::string& filename = "library_state.txt");
    void generate_report(const std::string& filename = "report.txt") const;
};

void print_library_stats(const LibraryManager& library);