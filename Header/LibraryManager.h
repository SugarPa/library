#pragma once
#include "Book.h"
#include "Reader.h"
#include "Collection.h"
#include <memory>
#include <string>
#include <string_view>
#include <vector>
#include <cstddef>
#include <map>
#include <set>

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
    struct LoadedBooks {
        Collection<std::unique_ptr<Book>> books;
        int max_id = 0;
    };
    void validate_load_filename(const std::string_view& filename) const;
    std::ifstream open_state_file(const std::string& filename) const;

    int read_state_header(std::ifstream& in, const std::string& filename) const;
    LoadedBooks read_books_section(std::ifstream& in, const std::string& filename);
    Collection<Reader> read_readers_section(std::ifstream& in, const std::string& filename) const;
    Collection<std::string> read_log_section(std::ifstream& in, const std::string& filename) const;

    std::unique_ptr<Book> create_book_by_tag(const std::string& tag,
        const std::string& filename);

    void apply_loaded_state(Collection<std::unique_ptr<Book>> books,
        Collection<Reader> readers,
        Collection<std::string> log,
        int loaded_next_id,
        int max_book_id,
        const std::string& filename);

public:
    LibraryManager();
    void log_user_action(std::string_view action) const;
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
    std::size_t restock_available_books(unsigned short add_copies) const;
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

    std::vector<const Book*> find_books_by_criteria(
        int min_year,
        std::string_view type_filter = "",
        bool only_available = false) const;

    const Book* find_book_with_min_specific_value() const;
    const Book* find_book_with_max_specific_value() const;

    std::size_t count_books_by_type(std::string_view type_name) const;
    std::size_t count_available_books() const;
    std::size_t count_readers_with_book_id(int book_id) const;

    std::map<std::string, std::vector<const Book*>, std::less<>> group_books_by_type() const;
    std::set<int> collect_unique_years() const;
    void find_books_by_criteria_from_console() const;
    void show_stl_analytics() const;
    void print_stl_analytics_report() const;
};

void print_library_stats(const LibraryManager& library);