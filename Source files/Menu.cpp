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
        << "3. Зарегистрировать читателя\n"
        << "4. Найти читателя по номеру билета\n"
        << "5. Выдать книгу читателю\n"
        << "6. Вернуть книгу\n"
        << "7. Очистить все данные\n"
        << "8. Удалить книгу\n"
        << "9. Отсортировать книги по году издания\n"
        << "10. Показать дополненную информацию про книги\n"
        << "11. Показать читателей по статусу выдачи (с книгой / без книги)\n"
        << "12. Пополнить экземпляры доступных книг\n"
        << "13. Показать журнал операций\n"
        << "14. Найти читателя по имени или по ID выданной книги\n"
        << "15. Сохранить состояние в файл\n"
        << "16. Загрузить состояние из файла\n"
        << "17. Сформировать текстовый отчёт\n"
        << "18. Поиск книг по нескольким критериям (год, тип, наличие)\n"
        << "19. STL-аналитика: мин/макс показатель, подсчёт, группировка\n"
        << "0. Выход\n\nВыберите действие: ";
}

static void handle_reader_action(LibraryManager& library, int choice) {
    switch (choice) {
    case 3:
        library.add_reader_from_console();
        break;
    case 4: {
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
    case 5: {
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
    case 6: {
        std::string card;
        std::cout << "Введите номер читательского билета: ";
        std::getline(std::cin >> std::ws, card);
        library.return_book(card);
        break;
    }
    default:
        break;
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

static void handle_search_books_by_criteria(const LibraryManager& library) {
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

    auto found = library.find_books_by_criteria(min_year, type_str, avail_opt == 1);
    std::cout << "\nНайдено книг (" << found.size() << "):\n";
    for (const Book* b : found) {
        b->print_info();
        std::cout << '\n';
    }
}

static void handle_menu_choice(LibraryManager& library, int choice) {
    switch (choice) {
    case 1:
        library.add_book_from_console();
        break;
    case 2:
        library.show_all_books();
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        handle_reader_action(library, choice);
        break;
    case 7:
        library.clear_all_data();
        break;
    case 8:
        handle_delete_book(library);
        break;
    case 9:
        library.sort_books_by_year();
        std::cout << "Книги отсортированы по году издания." << std::endl;
        library.show_all_books();
        break;
    case 10:
        library.show_detailed_inf();
        break;
    case 11:
        handle_find_readers_by_status(library);
        break;
    case 12: {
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
    case 13:
        library.show_operation_log();
        break;
    case 14:
        handle_find_reader_by_criterion(library);
        break;
    case 15:
        library.save_state_to_file("library_state.txt");
        std::cout << "Состояние успешно сохранено в library_state.txt." << std::endl;
        break;
    case 16:
        library.load_state_from_file("library_state.txt");
        std::cout << "Состояние успешно загружено из library_state.txt." << std::endl;
        break;
    case 17:
        library.generate_report("report.txt");
        std::cout << "Текстовый отчёт успешно сформирован в report.txt." << std::endl;
        break;
    case 18:
        handle_search_books_by_criteria(library);
        break;
    case 19:
        library.print_stl_analytics_report();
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