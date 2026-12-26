#ifndef FORMAT_HPP
#define FORMAT_HPP

#include <string>
#include <stdexcept>
#include <cstddef>

struct Format {
    std::string order;
    char valueStart;
    char valueEnd;
    char leftStart;
    char leftEnd;
    char rightStart;
    char rightEnd;

    static Format Parse(const std::string& format) {
        Format result{};
        bool hasK = false;
        bool hasL = false;
        bool hasR = false;

        for (size_t i = 0; i < format.size(); i++) {
            if (format[i] == 'K' || format[i] == 'L' || format[i] == 'R') {
                if (i == 0 || i + 1 >= format.size()) {
                    throw std::invalid_argument("Invalid format");
                }
                if (format[i] == 'K') {
                    if (hasK) throw std::invalid_argument("Duplicate K");
                    hasK = true;
                    result.order += 'K';
                    result.valueStart = format[i - 1];
                    result.valueEnd = format[i + 1];
                }
                else if (format[i] == 'L') {
                    if (hasL) throw std::invalid_argument("Duplicate L");
                    hasL = true;
                    result.order += 'L';
                    result.leftStart = format[i - 1];
                    result.leftEnd = format[i + 1];
                }
                else {
                    if (hasR) throw std::invalid_argument("Duplicate R");
                    hasR = true;
                    result.order += 'R';
                    result.rightStart = format[i - 1];
                    result.rightEnd = format[i + 1];
                }
            }
        }
        if (!hasK || !hasL || !hasR)
            throw std::invalid_argument("Format must contain K, L and R");
        return result;
    }
};

#endif
