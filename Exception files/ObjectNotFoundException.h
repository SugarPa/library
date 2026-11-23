#pragma once
#include "LibraryException.h"
#include <string>

class ObjectNotFoundException : public LibraryException {
public:
    explicit ObjectNotFoundException(const std::string& message)
        : LibraryException("Объект не найден: " + message) {
    }
};