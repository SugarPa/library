#include "Menu.h"
#include "LibraryManager.h"
#include "PrintedBook.h"
#include "EBook.h"
#include "AudioBook.h"
#include "InvalidDataException.h"
#include "ObjectNotFoundException.h"
#include "DuplicateIdException.h"
#include "LimitExceededException.h"
#include "InvalidOperationException.h"
#include "OutOfRangeException.h"
#include "LibraryException.h"
#include <iostream>
#include <limits>
#include <memory>

static void print_menu() {
    std::cout << "\nМеню:\n"
        << "1. Добавить книгу\n"
        << "2. Показать все книги\n"
        << "3. Найти книгу по ID\n"
        << "4. Найти книгу по названию\n"
        << "5. Зарегистрировать читателя\n"
        << "6. Показать всех читателей\n"
        << "7. Найти читателя по номеру билета\n"
        << "8. Выдать книгу читателю\n"
        << "9. Вернуть книгу\n"
        << "10. Статистика библиотеки\n"
        << "11. Очистить все данные\n"
        << "12. Удалить книгу\n"
        << "13. Изменить информацию о читателе\n"
        << "14. Отсортировать книги по году издания\n"
        << "15. Найти самую старую книгу\n"
        << "16. Рассчитать вес бумажной книги\n"
        << "17. Рассчитать время скачивания электронной книги\n"
        << "18. Показать отформатированную длительность аудиокниги\n"
        << "19. Показать дополненную информацию про книги\n"
        << "20. Найти книги начиная с указанного года\n"
        << "21. Показать читателей по статусу выдачи (с книгой / без книги)\n"
        << "22. Пополнить экземпляры доступных книг\n"
        << "23. Показать журнал операций\n"
        << "24. Найти читателя по имени или по ID выданной книги\n"
        << "25. Сохранить состояние в файл\n"
        << "26. Загрузить состояние из файла\n"
        << "27. Сформировать текстовый отчёт\n"
        << "0. Выход\n\nВыберите действие: ";
}

static void handle_specific_book_action(const LibraryManager& library, int choice) {
    int id;
    std::cout << "Введите ID книги: ";
    if (!(std::cin >> id)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный ввод ID книги");
    }

    const Book* book = library.find_book_by_id(id);

    if (choice == 16) {
        if (const auto* pBook = dynamic_cast<const PrintedBook*>(book); pBook) {
            std::cout << "Примерный вес книги \"" << pBook->get_title()
                << "\": " << pBook->calculate_weight_grams() << " г." << std::endl;
        }
        else {
            throw InvalidOperationException("выбранная книга не является печатной");
        }
    }
    else if (choice == 17) {
        if (const auto* eBook = dynamic_cast<const EBook*>(book); eBook) {
            double speed;
            std::cout << "Введите скорость скачивания (Мбит/с): ";
            if (!(std::cin >> speed)) {
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                throw InvalidDataException("некорректный ввод скорости скачивания");
            }
            double time_sec = eBook->calculate_download_time(speed);
            std::cout << "Время скачивания книги \"" << eBook->get_title()
                << "\": " << time_sec << " сек." << std::endl;
        }
        else {
            throw InvalidOperationException("выбранная книга не является электронной");
        }
    }
    else if (choice == 18) {
        if (const auto* aBook = dynamic_cast<const AudioBook*>(book); aBook) {
            std::cout << "Длительность аудиокниги \"" << aBook->get_title()
                << "\": " << aBook->duration_formatted() << std::endl;
        }
        else {
            throw InvalidOperationException("выбранная книга не является аудиокнигой");
        }
    }
}

static void handle_reader_action(LibraryManager& library, int choice) {
    switch (choice) {
    case 5:
        library.add_reader_from_console();
        break;
    case 6:
        library.show_all_readers();
        break;
    case 7: {
        std::string card;
        std::cout << "Введите номер читательского билета: ";
        std::getline(std::cin >> std::ws, card);
        const Reader* reader = library.find_reader_by_card(card);
        if (!reader) {
            throw ObjectNotFoundException("читатель с таким номером билета не найден");
        }
        std::cout << "\nНайден читатель:\n" << *reader << std::endl;
        break;
    }
    case 8: {
        std::string card;
        int book_id;
        std::cout << "Введите номер читательского билета: ";
        std::getline(std::cin >> std::ws, card);
        std::cout << "Введите ID книги: ";
        if (!(std::cin >> book_id)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректный ввод ID книги");
        }
        library.borrow_book(card, book_id);
        break;
    }
    case 9: {
        std::string card;
        std::cout << "Введите номер читательского билета: ";
        std::getline(std::cin >> std::ws, card);
        library.return_book(card);
        break;
    }
    case 13: {
        std::string card;
        std::cout << "Введите номер читательского билета: ";
        std::getline(std::cin >> std::ws, card);
        library.edit_reader(card);
        break;
    }
    default:
        break;
    }
}

static void handle_find_books_by_year(const LibraryManager& library) {
    int min_year;
    std::cout << "Введите минимальный год издания: ";
    if (!(std::cin >> min_year)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный ввод минимального года");
    }
    if (auto found_books = library.find_books_from_year(min_year); found_books.empty()) {
        std::cout << "Книг начиная с " << min_year << " года не найдено." << std::endl;
    }
    else {
        std::cout << "\nНайдено книг (" << found_books.size() << "):\n";
        for (const Book* b : found_books) {
            b->print_info();
            std::cout << std::endl;
        }
    }
}

static void handle_find_readers_by_status(const LibraryManager& library) {
    int status_choice;
    std::cout << "1 — читатели с книгой на руках\n2 — читатели без книг\nВыбор: ";
    if (!(std::cin >> status_choice) || (status_choice != 1 && status_choice != 2)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный выбор статуса читателя");
    }
    bool with_book = (status_choice == 1);
    if (auto matched = library.find_readers_with_books(with_book); matched.empty()) {
        std::cout << "Подходящих читателей не найдено." << std::endl;
    }
    else {
        std::cout << "\nНайдено читателей (" << matched.size() << "):\n";
        for (const Reader* r : matched) {
            std::cout << *r << std::endl;
        }
    }
}

static void handle_find_reader_by_criterion(const LibraryManager& library) {
    int mode;
    std::cout << "1 — поиск по имени\n2 — поиск по ID выданной книги\nВыбор: ";
    if (!(std::cin >> mode)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный ввод критерия поиска");
    }

    if (mode == 1) {
        std::string name;
        std::cout << "Введите имя читателя: ";
        std::getline(std::cin >> std::ws, name);
        if (auto found = library.find_readers_by_name(name); found.empty()) {
            std::cout << "Читатели с именем \"" << name << "\" не найдены." << std::endl;
        }
        else {
            std::cout << "\nНайдено читателей (" << found.size() << "):\n";
            for (const Reader* r : found) {
                std::cout << *r << std::endl;
            }
        }
    }
    else if (mode == 2) {
        int book_id;
        std::cout << "Введите ID книги: ";
        if (!(std::cin >> book_id)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректный ввод ID книги");
        }
        if (auto found = library.find_readers_by_borrowed_book_id(book_id); found.empty()) {
            std::cout << "Читателей с выданной книгой ID " << book_id << " не найдено." << std::endl;
        }
        else {
            std::cout << "\nНайдено читателей (" << found.size() << "):\n";
            for (const Reader* r : found) {
                std::cout << *r << std::endl;
            }
        }
    }
    else {
        throw InvalidDataException(std::format("неверный критерий поиска читателя: {}", mode));
    }
}

static void handle_delete_book(LibraryManager& library) {
    int book_id;
    std::cout << "Введите ID книги для удаления: ";
    if (!(std::cin >> book_id)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        throw InvalidDataException("некорректный ввод ID книги для удаления");
    }
    library.remove_book_by_id(book_id);
}

static void handle_menu_choice(LibraryManager& library, int choice) {
    switch (choice) {
    case 1:
        library.add_book_from_console();
        break;
    case 2:
        library.show_all_books();
        break;
    case 3: {
        int id;
        std::cout << "Введите ID книги: ";
        if (!(std::cin >> id)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректный ввод ID книги");
        }
        const Book* book = library.find_book_by_id(id);
        if (!book) {
            throw ObjectNotFoundException("книга с таким ID не найдена");
        }
        std::cout << "\nНайдена книга:\n";
        book->print_info();
        std::cout << std::endl;
        break;
    }
    case 4: {
        std::string title;
        std::cout << "Введите название книги: ";
        std::getline(std::cin >> std::ws, title);
        const Book* book = library.find_book_by_title(title);
        if (!book) {
            throw ObjectNotFoundException("книга с таким названием не найдена");
        }
        std::cout << "\nНайдена книга:\n";
        book->print_info();
        std::cout << std::endl;
        break;
    }
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 13:
        handle_reader_action(library, choice);
        break;
    case 10:
        print_library_stats(library);
        break;
    case 11:
        library.clear_all_data();
        break;
    case 12:
        handle_delete_book(library);
        break;
    case 14:
        library.sort_books_by_year();
        std::cout << "Книги отсортированы по году издания." << std::endl;
        library.show_all_books();
        break;
    case 15: {
        if (const Book* oldest = library.get_oldest_book(); oldest != nullptr) {
            std::cout << "\nСамая старая книга:\n";
            oldest->print_info();
            std::cout << std::endl;
        }
        else {
            std::cout << "Библиотека пуста!" << std::endl;
        }
        break;
    }
    case 16:
    case 17:
    case 18:
        handle_specific_book_action(library, choice);
        break;
    case 19:
        library.show_detailed_inf();
        break;
    case 20:
        handle_find_books_by_year(library);
        break;
    case 21:
        handle_find_readers_by_status(library);
        break;
    case 22: {
        unsigned short add_copies;
        std::cout << "На сколько увеличить количество экземпляров для книг в наличии: ";
        if (!(std::cin >> add_copies)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            throw InvalidDataException("некорректное число экземпляров для пополнения");
        }
        std::size_t updated = library.restock_available_books(add_copies);
        std::cout << "Обновлено наименований книг: " << updated << std::endl;
        break;
    }
    case 23:
        library.show_operation_log();
        break;
    case 24:
        handle_find_reader_by_criterion(library);
        break;
    case 25:
        library.save_state_to_file("library_state.txt");
        std::cout << "Состояние успешно сохранено в library_state.txt." << std::endl;
        break;
    case 26:
        library.load_state_from_file("library_state.txt");
        std::cout << "Состояние успешно загружено из library_state.txt." << std::endl;
        break;
    case 27:
        library.generate_report("report.txt");
        std::cout << "Текстовый отчёт успешно сформирован в report.txt." << std::endl;
        break;
    case 0:
        std::cout << "Выход из программы." << std::endl;
        break;
    default:
        throw InvalidDataException(std::format("неизвестный пункт меню: {}", choice));
    }
}

void run_menu() {
    LibraryManager library;
    int choice = -1;

    try {
        library += std::make_unique<PrintedBook>(1, "Peter Pan", "HarperCollins", 1911, 3, 200);
        library += std::make_unique<EBook>(2, "C++ Primer", "Addison-Wesley", 2013, 2, 5.4, "PDF");
        library += std::make_unique<AudioBook>(3, "The Hobbit", "HarperAudio", 1937, 4, 650, "Rob Inglis");

        library += Reader("Ivan Petrov", "B-001");
        library += Reader("Mariah Smernova", "B-002");
        library += Reader("Alexey Vorobiev", "B-003");
    }
    catch (const LibraryException& ex) {
        std::cerr << "[Ошибка инициализации]: " << ex.what() << std::endl;
    }

    while (true) {
        print_menu();

        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            choice = -1;
            std::cerr << "[Ввод]: некорректный ввод пункта меню. Введите число." << std::endl;
            continue;
        }

        if (choice == 0) {
            std::cout << "Выход из программы." << std::endl;
            break;
        }

        try {
            handle_menu_choice(library, choice);
        }
        catch (const DuplicateIdException& ex) {
            std::cerr << "[Конфликт ID]: " << ex.what() << std::endl;
        }
        catch (const ObjectNotFoundException& ex) {
            std::cerr << "[Поиск]: " << ex.what() << std::endl;
        }
        catch (const LimitExceededException& ex) {
            std::cerr << "[Ограничение]: " << ex.what() << std::endl;
        }
        catch (const InvalidOperationException& ex) {
            std::cerr << "[Операция]: " << ex.what() << std::endl;
        }
        catch (const OutOfRangeException& ex) {
            std::cerr << "[Диапазон]: " << ex.what() << std::endl;
        }
        catch (const InvalidDataException& ex) {
            std::cerr << "[Данные]: " << ex.what() << std::endl;
        }
        catch (const LibraryException& ex) {
            std::cerr << "[Библиотека]: " << ex.what() << std::endl;
        }
    }
}