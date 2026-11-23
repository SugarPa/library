#pragma once
#include "LibraryException.h"
#include <string>

class DuplicateIdException : public LibraryException {
public:
    explicit DuplicateIdException(const std::string& message)
        : LibraryException("Дублирующий идентификатор: " + message) {
    }
};