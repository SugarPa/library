#pragma once
#include "LibraryException.h"
#include <string>

class InvalidOperationException : public LibraryException {
public:
    explicit InvalidOperationException(const std::string& message)
        : LibraryException("Недопустимая операция: " + message) {
    }
};