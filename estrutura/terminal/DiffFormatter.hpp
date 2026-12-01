#ifndef ESTRUTURA_TERMINAL_DIFF_FORMATTER_H
#define ESTRUTURA_TERMINAL_DIFF_FORMATTER_H

#include <string>

#include "estrutura/nucleo/TextDiff.hpp"
#include "estrutura/terminal/Colors.hpp"

namespace estrutura::terminal {
    class DiffFormatter {
    public:
        [[nodiscard]] static std::string format(const nucleo::TextDiff &diff, Colors colors = Colors::Off);
    };
}
#endif