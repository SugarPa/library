#pragma once
#include "LibraryException.h"
#include <string>

class LimitExceededException : public LibraryException {
public:
    explicit LimitExceededException(const std::string& message)
        : LibraryException("Нарушение ограничения: " + message) {
    }
};