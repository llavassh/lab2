#pragma once
#include <string>

// Составной ключ (FirstName, LastName, BirthYear).
struct CompositeKey {
    std::string firstName;
    std::string lastName;
    int birthYear;

    CompositeKey() : firstName(), lastName(), birthYear(0) {}
    CompositeKey(const std::string& first, const std::string& last, int year)
        : firstName(first), lastName(last), birthYear(year) {}

    bool operator<(const CompositeKey& other) const {
        if (firstName != other.firstName) return firstName < other.firstName;
        if (lastName != other.lastName) return lastName < other.lastName;
        return birthYear < other.birthYear;
    }
    bool operator>(const CompositeKey& other) const { return other < *this; }
    bool operator==(const CompositeKey& other) const {
        return firstName == other.firstName && lastName == other.lastName && birthYear == other.birthYear;
    }
};
