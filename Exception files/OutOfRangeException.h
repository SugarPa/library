#pragma once
#include "LibraryException.h"
#include <string>
#include <format>

class OutOfRangeException : public LibraryException {
public:
    OutOfRangeException(std::size_t index, std::size_t size)
        : LibraryException(std::format(
            "Выход за пределы диапазона: индекс {} при размере контейнера {}",
            index, size)) {
    }

    explicit OutOfRangeException(const std::string& message)
        : LibraryException("Выход за пределы диапазона: " + message) {
    }
};