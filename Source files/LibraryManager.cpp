#include "LibraryManager.h"
#include "PrintedBook.h"
#include "EBook.h"
#include "AudioBook.h"
#include "InvalidDataException.h"
#include "ObjectNotFoundException.h"
#include "DuplicateIdException.h"
#include "LimitExceededException.h"
#include "InvalidOperationException.h"
#include <iostream>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <format>
#include <algorithm>
#include <limits>
#include <string_view>
#include <numeric>
#include <map>
#include <set>

LibraryManager::LibraryManager() = default;

std::string LibraryManager::current_timestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm local_time{};
#ifdef _WIN32
    localtime_s(&local_time, &t);
#else
    localtime_r(&t, &local_time);
#endif
    return std::format("{:04d}-{:02d}-{:02d} {:02d}:{:02d}:{:02d}",
        local_time.tm_year + 1900,
        local_time.tm_mon + 1,
        local_time.tm_mday,
        local_time.tm_hour,
        local_time.tm_min,
        local_time.tm_sec);
}

std::string LibraryManager::format_log_entry(std::string_view level, std::string_view entry) {
    return std::format("[{}] [{}] {}", current_timestamp(), level, entry);
}

void LibraryManager::append_to_external_log(const std::string& formatted_entry) const {
    if (log_file_path.empty()) {
        throw InvalidDataException("путь к файлу журнала не может быть пустым");
    }

    if (std::filesystem::path p(log_file_path); p.has_parent_path()) {
        std::error_code ec;
        std::filesystem::create_directories(p.parent_path(), ec);
        if (ec) {
            throw InvalidOperationException(std::format(
                "не удалось создать каталог для журнала \"{}\": {}",
                p.parent_path().string(), ec.message()));
        }
    }

    std::ofstream out(log_file_path, std::ios::app);
    if (!out.is_open()) {
        throw InvalidOperationException(std::format(
            "не удалось открыть файл журнала \"{}\" для записи", log_file_path));
    }

    out << formatted_entry << '\n';
    if (out.fail()) {
        throw InvalidOperationException(std::format(
            "ошибка при записи в файл журнала \"{}\"", log_file_path));
    }
}

void LibraryManager::log_operation(const std::string& entry, std::string_view level) const {
    const std::string formatted = format_log_entry(level, entry);
    operation_log.add(formatted);
    try {
        append_to_external_log(formatted);
    }
    catch (const LibraryException& ex) {
        std::cerr << "[Лог-файл]: " << ex.what() << std::endl;
    }
}

void LibraryManager::set_log_file_path(std::string_view path) {
    if (path.empty()) {
        log_operation("Ошибка смены пути журнала: путь пуст", "ERROR");
        throw InvalidDataException("путь к файлу журнала не может быть пустым");
    }
    log_file_path = std::string(path);
    log_operation(std::format("Изменён путь к файлу журнала на \"{}\"", log_file_path), "INFO");
}

std::string LibraryManager::get_log_file_path() const {
    return log_file_path;
}

void LibraryManager::show_recent_logs(std::size_t count) const {
    if (operation_log.empty()) {
        std::cout << "Журнал операций пуст." << std::endl;
        return;
    }

    const std::size_t total = operation_log.size();
    const std::size_t start = (count >= total) ? 0 : (total - count);

    std::cout << "\n--- Последние записи журнала (" << (total - start) << " из " << total << ") ---\n";
    for (std::size_t i = start; i < total; ++i) {
        std::cout << "[" << i << "] " << operation_log.at(i) << '\n';
    }
}

void LibraryManager::clear_external_log() {
    if (std::ofstream out(log_file_path, std::ios::trunc); !out.is_open()) {
        throw InvalidOperationException(std::format(
            "не удалось очистить файл журнала \"{}\"", log_file_path));
    }
    operation_log.clear();
    log_operation("Журнал операций очищен", "INFO");
}

void LibraryManager::add_book(std::unique_ptr<Book> book) {
    if (!book) {
        log_operation("Попытка добавить пустой указатель на книгу (nullptr)", "ERROR");
        throw InvalidDataException("книга не может быть nullptr");
    }
    if (book->get_id() <= 0) {
        book->set_id(next_book_id++);
    }
    else if (book->get_id() >= next_book_id) {
        next_book_id = book->get_id() + 1;
    }
    if (books.contains_if([&book](const auto& b) { return b && b->get_id() == book->get_id(); })) {
        log_operation(std::format("Ошибка добавления книги: дублирующий ID={}", book->get_id()), "ERROR");
        throw DuplicateIdException(std::format("книга с ID={} уже существует", book->get_id()));
    }

    int id = book->get_id();
    std::string title = book->get_title();
    std::string type_name = book->get_type_name();
    books.add(std::move(book));
    log_operation(std::format(R"(Добавлена книга [ID={}, тип="{}"]: "{}")", id, type_name, title), "INFO");
}

void LibraryManager::add_book_from_console() {
    int type_choice = 0;
    std::cout << "\nВыберите тип книги:\n"
        << "1. Печатная книга\n"
        << "2. Электронная книга\n"
        << "3. Аудиокнига\n"
        << "Выбор: ";
    if (!(std::cin >> type_choice) || (type_choice < 1 || type_choice > 3)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный выбор типа книги");
    }

    int id = 0;
    std::cout << "Введите ID книги (0 для автогенерации): ";
    if (!(std::cin >> id)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный ввод ID книги");
    }

    PrintedBook temp_book(0, "Временная книга", "Временное издательство", 0, 0, 1);
    std::cin >> static_cast<Book&>(temp_book);

    if (type_choice == 1) {
        int pages = 0;
        std::cout << "Введите количество страниц: ";
        if (!(std::cin >> pages)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректный ввод количества страниц");
        }
        add_book(std::make_unique<PrintedBook>(
            id, temp_book.get_title(), temp_book.get_publisher(),
            temp_book.get_year(), temp_book.get_copies(), pages));
    }
    else if (type_choice == 2) {
        double size_mb = 0.0;
        std::string fmt;
        std::cout << "Введите размер файла (МБ): ";
        if (!(std::cin >> size_mb)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректный ввод размера файла");
        }
        std::cout << "Введите формат (например, PDF, EPUB, FB2): ";
        std::getline(std::cin >> std::ws, fmt);
        add_book(std::make_unique<EBook>(
            id, temp_book.get_title(), temp_book.get_publisher(),
            temp_book.get_year(), temp_book.get_copies(), size_mb, fmt));
    }
    else if (type_choice == 3) {
        int duration = 0;
        std::string narrator;
        std::cout << "Введите длительность (в минутах): ";
        if (!(std::cin >> duration)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректный ввод длительности");
        }
        std::cout << "Введите имя чтеца: ";
        std::getline(std::cin >> std::ws, narrator);
        add_book(std::make_unique<AudioBook>(
            id, temp_book.get_title(), temp_book.get_publisher(),
            temp_book.get_year(), temp_book.get_copies(), duration, narrator));
    }
}

void LibraryManager::show_all_books() const {
    if (books.empty()) {
        std::cout << "\nКаталог книг пуст." << std::endl;
        return;
    }
    std::cout << "\n--- Список книг (" << books.size() << ") ---\n";
    for (const auto& b : books) {
        if (b) {
            b->print_info();
            std::cout << '\n';
        }
    }
}

void LibraryManager::remove_book(const Book& book) {
    remove_book_by_id(book.get_id());
}

void LibraryManager::remove_book_by_id(int book_id) {
    const auto* found = books.get_by_key(book_id, [](const auto& b) { return b ? b->get_id() : -1; });
    if (!found || !(*found)) {
        log_operation(std::format("Ошибка удаления: книга с ID={} не найдена", book_id), "ERROR");
        throw ObjectNotFoundException(std::format("книга с ID={} не найдена", book_id));
    }
    std::string title = (*found)->get_title();
    books.remove_if([book_id](const auto& b) { return b && b->get_id() == book_id; });
    log_operation(std::format("Удалена книга [ID={}]: \"{}\"", book_id, title), "INFO");
}

void LibraryManager::add_reader(const Reader& reader) {
    if (readers.contains_if([&reader](const Reader& r) { return r.get_library_card() == reader.get_library_card(); })) {
        log_operation(std::format("Ошибка регистрации читателя: дублирующий билет \"{}\"", reader.get_library_card()), "ERROR");
        throw DuplicateIdException(std::format("читатель с билетом \"{}\" уже зарегистрирован", reader.get_library_card()));
    }
    readers.add(reader);
    log_operation(std::format(R"(Зарегистрирован читатель "{}" (билет: "{}"))", reader.get_name(), reader.get_library_card()), "INFO");
}

void LibraryManager::add_reader_from_console() {
    Reader r;
    std::cin >> r;
    add_reader(r);
}

void LibraryManager::show_all_readers() const {
    if (readers.empty()) {
        std::cout << "\nСписок читателей пуст." << std::endl;
        return;
    }
    std::cout << "\n--- Список читателей (" << readers.size() << ") ---\n";
    for (const auto& r : readers) {
        std::cout << r << '\n';
    }
}

void LibraryManager::edit_reader(const std::string& library_card) {
    Reader* reader = find_reader_by_card(library_card);
    if (!reader) {
        log_operation(std::format("Ошибка редактирования: читатель с билетом \"{}\" не найден", library_card), "ERROR");
        throw ObjectNotFoundException(std::format("читатель с билетом \"{}\" не найден", library_card));
    }

    std::cout << "Текущие данные: " << *reader << '\n';
    std::cout << "Введите новое имя читателя: ";
    std::string new_name;
    std::getline(std::cin >> std::ws, new_name);
    reader->set_name(new_name);

    std::cout << "Введите новый номер билета (или оставьте прежний): ";
    std::string new_card;
    std::getline(std::cin >> std::ws, new_card);
    if (!new_card.empty() && new_card != library_card) {
        if (readers.contains_if([&new_card](const Reader& r) { return r.get_library_card() == new_card; })) {
            throw DuplicateIdException(std::format("читатель с билетом \"{}\" уже зарегистрирован", new_card));
        }
        reader->set_library_card(new_card);
    }

    log_operation(std::format("Обновлены данные читателя (билет: \"{}\")", reader->get_library_card()), "INFO");
    std::cout << "Данные читателя обновлены.\n";
}

void LibraryManager::remove_reader_by_card(const std::string& library_card) {
    const Reader* reader = find_reader_by_card(library_card);
    if (!reader) {
        log_operation(std::format("Ошибка удаления: читатель с билетом \"{}\" не найден", library_card), "ERROR");
        throw ObjectNotFoundException(std::format("читатель с билетом \"{}\" не найден", library_card));
    }
    std::string name = reader->get_name();
    readers.remove_if([&library_card](const Reader& r) { return r.get_library_card() == library_card; });
    log_operation(std::format(R"(Удалён читатель "{}" (билет: "{}"))", name, library_card), "INFO");
}

bool LibraryManager::borrow_book(const std::string& library_card, int book_id) {
    Reader* reader = readers.get_by_key(library_card, [](const Reader& r) { return r.get_library_card(); });
    if (!reader) {
        log_operation(std::format("Отказ в выдаче книги ID={}: читатель \"{}\" не найден", book_id, library_card), "WARN");
        throw ObjectNotFoundException(std::format("читатель с билетом \"{}\" не найден", library_card));
    }
    if (reader->has_book_now()) {
        log_operation(std::format("Отказ в выдаче книги ID={} читателю \"{}\": уже на руках книга ID={}", book_id, library_card, reader->get_borrowed_book_id()), "WARN");
        throw InvalidOperationException("читатель уже взял книгу и ещё не вернул её");
    }

    const auto* book_ptr = books.get_by_key(book_id, [](const auto& b) { return b ? b->get_id() : -1; });
    if (!book_ptr || !(*book_ptr)) {
        log_operation(std::format("Отказ в выдаче читателю \"{}\": книга ID={} не найдена", library_card, book_id), "ERROR");
        throw ObjectNotFoundException(std::format("книга с ID={} не найдена", book_id));
    }
    if ((*book_ptr)->get_copies() <= 0) {
        log_operation(std::format("Отказ в выдаче читателю \"{}\": нет свободных экземпляров книги ID={}", library_card, book_id), "WARN");
        throw InvalidOperationException("нет доступных экземпляров книги");
    }

    (*book_ptr)->set_copies((*book_ptr)->get_copies() - 1);
    reader->borrow_book(book_id);
    log_operation(std::format(R"(Выдана книга [ID={}, "{}"] читателю "{}" (билет: "{}"))", book_id, (*book_ptr)->get_title(), reader->get_name(), library_card), "INFO");
    return true;
}

bool LibraryManager::return_book(const std::string& library_card) {
    Reader* reader = readers.get_by_key(library_card, [](const Reader& r) { return r.get_library_card(); });
    if (!reader) {
        log_operation(std::format("Ошибка возврата: читатель \"{}\" не найден", library_card), "ERROR");
        throw ObjectNotFoundException(std::format("читатель с билетом \"{}\" не найден", library_card));
    }
    if (!reader->has_book_now()) {
        log_operation(std::format("Отказ в возврате: у читателя \"{}\" нет выданной книги", library_card), "WARN");
        throw InvalidOperationException("у читателя нет выданной книги");
    }

    int book_id = reader->get_borrowed_book_id();
    if (const auto* book_ptr = books.get_by_key(book_id, [](const auto& b) { return b ? b->get_id() : -1; }); book_ptr && *book_ptr) {
        (*book_ptr)->set_copies((*book_ptr)->get_copies() + 1);
    }
    reader->return_book();
    log_operation(std::format(R"(Возвращена книга [ID={}] от читателя "{}" (билет: "{}"))", book_id, reader->get_name(), library_card), "INFO");
    return true;
}

Book* LibraryManager::find_book_by_id(int id) {
    const auto* found = books.get_by_key(id, [](const auto& b) { return b ? b->get_id() : -1; });
    if (!found || !(*found)) {
        throw ObjectNotFoundException(std::format("книга с ID={} не найдена", id));
    }
    return found->get();
}

const Book* LibraryManager::find_book_by_id(int id) const {
    const auto* found = books.get_by_key(id, [](const auto& b) { return b ? b->get_id() : -1; });
    if (!found || !(*found)) {
        throw ObjectNotFoundException(std::format("книга с ID={} не найдена", id));
    }
    return found->get();
}

Book* LibraryManager::find_book_by_title(std::string_view title) {
    const auto* found = books.find_if([title](const auto& b) { return b && b->get_title() == title; });
    if (!found || !(*found)) {
        throw ObjectNotFoundException(std::format("книга с названием \"{}\" не найдена", title));
    }
    return found->get();
}

const Book* LibraryManager::find_book_by_title(std::string_view title) const {
    const auto* found = books.find_if([title](const auto& b) { return b && b->get_title() == title; });
    if (!found || !(*found)) {
        throw ObjectNotFoundException(std::format("книга с названием \"{}\" не найдена", title));
    }
    return found->get();
}

Reader* LibraryManager::find_reader_by_card(const std::string& library_card) {
    Reader* found = readers.get_by_key(library_card, [](const Reader& r) { return r.get_library_card(); });
    if (!found) {
        throw ObjectNotFoundException(std::format("читатель с билетом \"{}\" не найден", library_card));
    }
    return found;
}

const Reader* LibraryManager::find_reader_by_card(const std::string& library_card) const {
    const Reader* found = readers.get_by_key(library_card, [](const Reader& r) { return r.get_library_card(); });
    if (!found) {
        throw ObjectNotFoundException(std::format("читатель с билетом \"{}\" не найден", library_card));
    }
    return found;
}

std::vector<const Book*> LibraryManager::find_books_from_year(int min_year) const {
    std::vector<const Book*> result;
    for (const auto& book : books) {
        if (book && book->get_year() >= min_year) {
            result.push_back(book.get());
        }
    }
    return result;
}

std::vector<const Reader*> LibraryManager::find_readers_with_books(bool has_book) const {
    std::vector<const Reader*> result;
    for (const auto& r : readers) {
        if (r.has_book_now() == has_book) {
            result.push_back(&r);
        }
    }
    return result;
}

std::vector<const Reader*> LibraryManager::find_readers_by_name(std::string_view name) const {
    std::vector<const Reader*> result;
    for (const auto& r : readers) {
        if (r.get_name() == name) {
            result.push_back(&r);
        }
    }
    return result;
}

std::vector<const Reader*> LibraryManager::find_readers_by_borrowed_book_id(int book_id) const {
    std::vector<const Reader*> result;
    for (const auto& r : readers) {
        if (r.has_book_now() && r.get_borrowed_book_id() == book_id) {
            result.push_back(&r);
        }
    }
    return result;
}

void LibraryManager::sort_books_by_year() {
    std::ranges::sort(books, [](const auto& a, const auto& b) {
        if (!a) return false;
        if (!b) return true;
        return *a < *b;
        });
    log_operation("Каталог книг отсортирован по году издания", "INFO");
}

const Book* LibraryManager::get_oldest_book() const {
    const Book* oldest = nullptr;
    for (const auto& b : books) {
        if (!b) continue;
        if (!oldest || *b < *oldest) {
            oldest = b.get();
        }
    }
    return oldest;
}

std::size_t LibraryManager::restock_available_books(unsigned short add_copies) const{
    if (add_copies == 0) {
        throw InvalidDataException("количество добавляемых экземпляров должно быть больше 0");
    }

    std::size_t updated = 0;
    for (const auto& b : books) {
        if (!b || !b->is_available()) continue;
        unsigned short current = b->get_copies();
        if (add_copies > std::numeric_limits<unsigned short>::max() - current) {
            throw LimitExceededException(std::format(
                "превышен лимит экземпляров для книги \"{}\" (ID={})", b->get_title(), b->get_id()));
        }
        b->set_copies(static_cast<unsigned short>(current + add_copies));
        ++updated;
    }

    log_operation(std::format("Пополнены экземпляры для {} наименований книг (+{})", updated, add_copies), "INFO");
    return updated;
}
void LibraryManager::validate_load_filename(const std::string_view& filename) const {
    if (filename.empty()) {
        log_operation("Ошибка загрузки: имя файла пусто", "ERROR");
        throw InvalidDataException("имя файла загрузки не может быть пустым");
    }
}
std::ifstream LibraryManager::open_state_file(const std::string& filename) const {
    std::ifstream in(filename);
    if (!in.is_open()) {
        log_operation(std::format("Ошибка загрузки: файл \"{}\" не найден", filename), "ERROR");
        throw ObjectNotFoundException(std::format("файл \"{}\" не найден", filename));
    }
    return in;
}
int LibraryManager::read_state_header(std::ifstream& in,
    const std::string& filename) const {
    int loaded_next_id = 0;

    if (std::string header;
        !std::getline(in >> std::ws, header)
        || header != "LIBRARY_STATE_V1"
        || !(in >> loaded_next_id)
        || loaded_next_id <= 0) {

        log_operation(std::format("Ошибка загрузки: повреждён заголовок файла \"{}\"", filename), "ERROR");
        throw InvalidDataException("некорректный заголовок файла сохранения");
    }
    return loaded_next_id;
}

std::unique_ptr<Book> LibraryManager::create_book_by_tag(const std::string& tag,
    const std::string& filename) {
    if (tag == "PRINTED")
        return std::make_unique<PrintedBook>(1, "Tmp", "Tmp", 2000, 1, 1);
    if (tag == "EBOOK")
        return std::make_unique<EBook>(1, "Tmp", "Tmp", 2000, 1, 1.0, "PDF");
    if (tag == "AUDIO")
        return std::make_unique<AudioBook>(1, "Tmp", "Tmp", 2000, 1, 1, "Tmp");

    log_operation(std::format(R"(Ошибка загрузки из "{}": неизвестный тип книги "{}")",
        filename, tag), "ERROR");
    throw InvalidDataException("неизвестный тип книги в файле");
}

LibraryManager::LoadedBooks
LibraryManager::read_books_section(std::ifstream& in, const std::string& filename) {
    std::size_t book_count = 0;
    if (!(in >> book_count)) {
        log_operation(std::format("Ошибка загрузки: некорректное число книг в \"{}\"", filename), "ERROR");
        throw InvalidDataException("ошибка чтения количества книг");
    }

    LoadedBooks result;
    for (std::size_t i = 0; i < book_count; ++i) {
        std::string tag;
        if (!std::getline(in >> std::ws, tag)) {
            log_operation(std::format("Ошибка загрузки из \"{}\": ошибка чтения типа книги #{}",
                filename, i + 1), "ERROR");
            throw InvalidDataException("ошибка чтения типа книги");
        }

        auto book = create_book_by_tag(tag, filename);
        book->load_from_file(in);
        result.max_id = std::max(result.max_id, book->get_id());
        result.books.add(std::move(book));
    }
    return result;
}

Collection<Reader>
LibraryManager::read_readers_section(std::ifstream& in, const std::string& filename) const {
    std::size_t reader_count = 0;
    if (!(in >> reader_count)) {
        log_operation(std::format("Ошибка загрузки из \"{}\": ошибка чтения количества читателей",
            filename), "ERROR");
        throw InvalidDataException("ошибка чтения количества читателей");
    }

    Collection<Reader> loaded_readers;
    for (std::size_t i = 0; i < reader_count; ++i) {
        Reader r;
        r.load_from_file(in);
        loaded_readers.add(r);
    }
    return loaded_readers;
}

Collection<std::string>
LibraryManager::read_log_section(std::ifstream& in,
    const std::string& filename) const {
    std::size_t log_count = 0;
    if (!(in >> log_count)) {
        log_operation(std::format("Ошибка загрузки из \"{}\": ошибка чтения размера лога",
            filename), "ERROR");
        throw InvalidDataException("ошибка чтения размера лога");
    }

    Collection<std::string> log;
    for (std::size_t i = 0; i < log_count; ++i) {
        std::string line;
        if (!std::getline(in >> std::ws, line)) {
            log_operation(std::format("Ошибка загрузки из \"{}\": ошибка чтения строки лога #{}",
                filename, i + 1), "ERROR");
            throw InvalidDataException("ошибка чтения строки лога");
        }
        log.add(line);
    }
    return log;
}

void LibraryManager::apply_loaded_state(Collection<std::unique_ptr<Book>> loaded_books,
    Collection<Reader> loaded_readers,
    Collection<std::string> loaded_log,
    int loaded_next_id,
    int max_book_id,
    const std::string& filename) {
    books = std::move(loaded_books);
    readers = std::move(loaded_readers);
    operation_log = std::move(loaded_log);
    next_book_id = std::max(loaded_next_id, max_book_id + 1);

    log_operation(
        std::format("Загружено состояние из \"{}\" (книг: {}, читателей: {}, next_book_id={})",
            filename, books.size(), readers.size(), next_book_id), "INFO");
}

void LibraryManager::show_detailed_inf() const {
    if (books.empty()) {
        std::cout << "\nКаталог книг пуст." << std::endl;
        return;
    }

    std::cout << "\n--- Дополненная информация о книгах ---\n";
    for (const auto& b : books) {
        if (!b) continue;
        b->print_info();
        if (const auto* p = dynamic_cast<const PrintedBook*>(b.get())) {
            std::cout << " | Вес: " << p->calculate_weight_grams() << " г.";
        }
        else if (const auto* e = dynamic_cast<const EBook*>(b.get())) {
            std::cout << " | Размер: " << e->get_specific_value() << " МБ";
        }
        else if (const auto* a = dynamic_cast<const AudioBook*>(b.get())) {
            std::cout << " | Длительность: " << a->duration_formatted();
        }
        std::cout << '\n';
    }
}

void LibraryManager::clear_all_data() {
    books.clear();
    readers.clear();
    next_book_id = 1;
    log_operation("Все данные библиотеки (книги и читатели) очищены", "WARN");
    std::cout << "Все данные библиотеки очищены.\n";
}

std::size_t LibraryManager::get_books_count() const noexcept {
    return books.size();
}

std::size_t LibraryManager::get_readers_count() const noexcept {
    return readers.size();
}

std::size_t LibraryManager::get_total_copies() const noexcept {
    std::size_t total = 0;
    for (const auto& b : books) {
        if (b) total += b->get_copies();
    }
    return total;
}

std::size_t LibraryManager::get_readers_with_book_count() const noexcept {
    std::size_t count = 0;
    for (const auto& r : readers) {
        if (r.has_book_now()) ++count;
    }
    return count;
}

LibraryManager& LibraryManager::operator+=(std::unique_ptr<Book> book) {
    add_book(std::move(book));
    return *this;
}

LibraryManager& LibraryManager::operator+=(const Reader& reader) {
    add_reader(reader);
    return *this;
}

void LibraryManager::show_operation_log() const {
    if (operation_log.empty()) {
        std::cout << "Журнал операций пуст." << std::endl;
        return;
    }
    std::cout << "\n--- Журнал операций ---\n";
    for (std::size_t i = 0; i < operation_log.size(); ++i) {
        std::cout << "[" << i + 1 << "] " << operation_log.at(i) << '\n';
    }
}

void LibraryManager::save_state_to_file(const std::string& filename) const {
    if (filename.empty()) {
        log_operation("Ошибка сохранения: имя файла пусто", "ERROR");
        throw InvalidDataException("имя файла сохранения не может быть пустым");
    }

    std::ofstream out(filename);
    if (!out.is_open()) {
        log_operation(std::format("Ошибка сохранения: не удалось открыть файл \"{}\"", filename), "ERROR");
        throw InvalidOperationException(std::format("не удалось открыть файл \"{}\" для записи", filename));
    }

    out << "LIBRARY_STATE_V1\n" << next_book_id << '\n' << books.size() << '\n';
    for (const auto& book_ptr : books) {
        if (!book_ptr) {
            log_operation(std::format("Ошибка сохранения в \"{}\": обнаружен nullptr среди книг", filename), "ERROR");
            throw InvalidOperationException("обнаружен nullptr при сохранении книг");
        }
        if (dynamic_cast<const PrintedBook*>(book_ptr.get())) out << "PRINTED\n";
        else if (dynamic_cast<const EBook*>(book_ptr.get())) out << "EBOOK\n";
        else if (dynamic_cast<const AudioBook*>(book_ptr.get())) out << "AUDIO\n";
        else {
            log_operation(std::format("Ошибка сохранения в \"{}\": неизвестный тип книги", filename), "ERROR");
            throw InvalidDataException("неизвестный тип книги");
        }
        book_ptr->save_to_file(out);
    }

    out << readers.size() << '\n';
    for (const auto& r : readers) {
        r.save_to_file(out);
    }

    out << operation_log.size() << '\n';
    for (const auto& entry : operation_log) {
        out << entry << '\n';
    }

    if (out.fail()) {
        log_operation(std::format("Ошибка записи состояния в файл \"{}\"", filename), "ERROR");
        throw InvalidOperationException(std::format("ошибка записи в файл \"{}\"", filename));
    }

    log_operation(
        std::format("Сохранено состояние в \"{}\" (книг: {}, читателей: {}, записей лога: {})",
            filename, books.size(), readers.size(), operation_log.size()), "INFO");
}

void LibraryManager::load_state_from_file(const std::string& filename) {
    validate_load_filename(filename);
    std::ifstream in = open_state_file(filename);

    const int loaded_next_id = read_state_header(in, filename);
    LoadedBooks loaded_books = read_books_section(in, filename);
    Collection<Reader> loaded_readers = read_readers_section(in, filename);
    Collection<std::string> loaded_log = read_log_section(in, filename);

    apply_loaded_state(std::move(loaded_books.books),
        std::move(loaded_readers),
        std::move(loaded_log),
        loaded_next_id,
        loaded_books.max_id,
        filename);
}

void LibraryManager::log_user_action(std::string_view action) const {
    log_operation(std::string(action), "INFO");
}

void LibraryManager::generate_report(const std::string& filename) const {
    if (filename.empty()) {
        log_operation("Ошибка отчёта: имя файла пусто", "ERROR");
        throw InvalidDataException("имя файла отчёта не может быть пустым");
    }

    std::ofstream report(filename);
    if (!report.is_open()) {
        log_operation(std::format("Ошибка отчёта: не удалось открыть \"{}\"", filename), "ERROR");
        throw InvalidOperationException(std::format("не удалось открыть файл отчёта \"{}\"", filename));
    }

    const std::size_t total_copies = get_total_copies();
    const std::size_t readers_with_books = get_readers_with_book_count();
    const std::string generated_at = current_timestamp();

    report << "ОТЧЁТ ПО БИБЛИОТЕКЕ\n"
        << "Время формирования: " << generated_at << "\n"
        << "Наименований книг: " << books.size() << "\n"
        << "Всего экземпляров: " << total_copies << "\n"
        << "Читателей зарегистрировано: " << readers.size() << "\n"
        << "Читателей с книгой на руках: " << readers_with_books << "\n\n";

    report << "КАТАЛОГ КНИГ:\n";
    if (books.empty()) {
        report << "  (нет книг)\n";
    }
    else {
        for (const auto& b : books) {
            if (b) {
                report << "  - [ID=" << b->get_id() << "] \"" << b->get_title() << "\""
                    << " | Тип: " << b->get_type_name()
                    << " | Издательство: " << b->get_publisher()
                    << " | Год: " << b->get_year()
                    << " | Экземпляров: " << b->get_copies()
                    << " | Показатель: " << b->get_specific_value() << "\n";
            }
        }
    }

    report << "\nСПИСОК ЧИТАТЕЛЕЙ:\n";
    if (readers.empty()) {
        report << "  (нет читателей)\n";
    }
    else {
        for (const auto& r : readers) {
            report << "  - " << r.get_name()
                << " [Билет: " << r.get_library_card() << "] — ";
            if (r.has_book_now()) {
                report << "книга на руках (ID=" << r.get_borrowed_book_id() << ")\n";
            }
            else {
                report << "книг на руках нет\n";
            }
        }
    }

    if (report.fail()) {
        log_operation(std::format("Ошибка записи отчёта в \"{}\"", filename), "ERROR");
        throw InvalidOperationException(std::format("ошибка записи отчёта в \"{}\"", filename));
    }

    log_operation(
        std::format("Сформирован отчёт в \"{}\" (книг: {}, экземпляров: {}, читателей: {}, время: {})",
            filename, books.size(), total_copies, readers.size(), generated_at), "INFO");
}

void print_library_stats(const LibraryManager& library) {
    std::cout << "\n--- Статистика библиотеки ---\n"
        << "Наименований книг: " << library.get_books_count() << '\n'
        << "Всего экземпляров в наличии: " << library.get_total_copies() << '\n'
        << "Зарегистрировано читателей: " << library.get_readers_count() << '\n'
        << "Читателей с книгой на руках: " << library.get_readers_with_book_count() << '\n'
        << "Время формирования отчёта: " << '\n';
}

std::vector<const Book*> LibraryManager::find_books_by_criteria(
    int min_year,
    std::string_view type_filter,
    bool only_available) const {
    std::vector<const Book*> result;

    for (const auto& b : books) {
        if (!b) continue;
        if (b->get_year() < min_year) continue;
        if (!type_filter.empty() && b->get_type_name() != type_filter) continue;
        if (only_available && !b->is_available()) continue;

        result.push_back(b.get());
    }

    return result;
}

const Book* LibraryManager::find_book_with_min_specific_value() const {
    auto it = std::min_element(books.begin(), books.end(),
        [](const auto& a, const auto& b) {
            if (!a) return false;
            if (!b) return true;
            return a->get_specific_value() < b->get_specific_value();
        });
    return (it != books.end() && *it) ? it->get() : nullptr;
}

const Book* LibraryManager::find_book_with_max_specific_value() const {
    auto it = std::max_element(books.begin(), books.end(),
        [](const auto& a, const auto& b) {
            if (!a) return true;
            if (!b) return false;
            return a->get_specific_value() < b->get_specific_value();
        });
    return (it != books.end() && *it) ? it->get() : nullptr;
}

std::size_t LibraryManager::count_books_by_type(std::string_view type_name) const {
    return static_cast<std::size_t>(std::count_if(books.begin(), books.end(),
        [type_name](const auto& b) {
            return b && b->get_type_name() == type_name;
        }));
}

std::size_t LibraryManager::count_available_books() const {
    return static_cast<std::size_t>(std::count_if(books.begin(), books.end(),
        [](const auto& b) {
            return b && b->is_available();
        }));
}

std::size_t LibraryManager::count_readers_with_book_id(int book_id) const {
    return static_cast<std::size_t>(std::count_if(readers.begin(), readers.end(),
        [book_id](const Reader& r) {
            return r.has_book_now() && r.get_borrowed_book_id() == book_id;
        }));
}

std::map<std::string, std::vector<const Book*>, std::less<>> LibraryManager::group_books_by_type() const {
    std::map<std::string, std::vector<const Book*>, std::less<>> groups;
    std::for_each(books.begin(), books.end(), [&groups](const auto& b) {
        if (b) {
            groups[b->get_type_name()].push_back(b.get());
        }
        });
    return groups;
}

std::set<int> LibraryManager::collect_unique_years() const {
    std::set<int> years;
    std::for_each(books.begin(), books.end(), [&years](const auto& b) {
        if (b) {
            years.insert(b->get_year());
        }
        });
    return years;
}

void LibraryManager::print_stl_analytics_report() const {
    std::cout << "\n=== STL-аналитика библиотеки ===\n";
    std::cout << "Книг в наличии (экземпляров > 0): " << count_available_books() << '\n';
    std::cout << "Печатных книг: " << count_books_by_type("Печатная книга") << '\n';
    std::cout << "Электронных книг: " << count_books_by_type("Электронная книга") << '\n';
    std::cout << "Аудиокниг: " << count_books_by_type("Аудиокнига") << '\n';

    if (const Book* min_b = find_book_with_min_specific_value()) {
        std::cout << "Минимум по специфическому показателю (" << min_b->get_specific_value() << "): ";
        min_b->print_info();
        std::cout << '\n';
    }
    if (const Book* max_b = find_book_with_max_specific_value()) {
        std::cout << "Максимум по специфическому показателю (" << max_b->get_specific_value() << "): ";
        max_b->print_info();
        std::cout << '\n';
    }

    const auto years = collect_unique_years();
    std::cout << "Уникальные годы издания (" << years.size() << "): ";
    std::for_each(years.begin(), years.end(), [](int y) { std::cout << y << ' '; });
    std::cout << '\n';

    const auto grouped = group_books_by_type();
    std::cout << "Группировка по типам:\n";
    for (const auto& [type, list] : grouped) {
        std::cout << "  [" << type << "] — " << list.size() << " шт.\n";
    }
}

void LibraryManager::find_books_by_criteria_from_console() const {
    int min_year = 0;
    int type_opt = 0;
    int avail_opt = 0;

    std::cout << "Минимальный год издания: ";
    if (!(std::cin >> min_year)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный ввод года");
    }

    std::cout << "Тип (0 - любой, 1 - Печатная, 2 - Электронная, 3 - Аудиокнига): ";
    if (!(std::cin >> type_opt) || type_opt < 0 || type_opt > 3) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный выбор типа");
    }

    std::cout << "Только в наличии? (1 - да, 0 - нет): ";
    if (!(std::cin >> avail_opt) || (avail_opt != 0 && avail_opt != 1)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный выбор наличия");
    }

    std::string_view type_str;
    if (type_opt == 1) type_str = "Печатная книга";
    else if (type_opt == 2) type_str = "Электронная книга";
    else if (type_opt == 3) type_str = "Аудиокнига";

    const auto found = find_books_by_criteria(min_year, type_str, avail_opt == 1);
    std::cout << "\nНайдено книг (" << found.size() << "):\n";
    for (const Book* b : found) {
        b->print_info();
        std::cout << '\n';
    }
}

void LibraryManager::show_stl_analytics() const {
    print_stl_analytics_report();
}