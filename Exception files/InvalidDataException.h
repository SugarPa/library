#pragma once
#include "LibraryException.h"
#include <string>

class InvalidDataException : public LibraryException {
public:
    explicit InvalidDataException(const std::string& message)
        : LibraryException("Ошибка некорректных данных: " + message) {
    }
};
