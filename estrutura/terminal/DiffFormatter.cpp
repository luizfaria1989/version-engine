#include "DiffFormatter.hpp"
#include "estrutura/nucleo/WordEdit.hpp"

#include <sstream>

namespace estrutura::terminal {
    namespace {
        constexpr const char *red = "\033[31m";
        constexpr const char *green = "\033[32m";
        constexpr const char *yellow = "\033[33m";
        constexpr const char *reset = "\033[0m";

        std::string paint(const std::string &text, const char *color, const Colors colors) {
            if (colors == Colors::Off) {
                return text;
            }
            return color + text + reset;
        }

        std::string formatWord(const nucleo::WordEdit &word, const Colors colors) {
            switch (word.kind) {
                case nucleo::EditKind::Kept:
                    return word.before;
                case nucleo::EditKind::Changed:
                    return paint("[-" + word.before + "-]", red, colors) + paint("{+" + word.after + "+}", green, colors);
                case nucleo::EditKind::Removed:
                    return paint("[-" + word.before + "-]", red, colors);
                case nucleo::EditKind::Added:
                    return paint("{+" + word.after + "+}", green, colors);
            }
            return "";
        }

    }

    std::string DiffFormatter::format(const nucleo::TextDiff &diff, const Colors colors) {
        std::ostringstream text;

        if (diff.isIdentical()) {
            text << "Os arquivos são iguais.\n";
            return text.str();
        }

        for (const nucleo::LineEdit &line: diff.lines) {
            switch (line.kind) {
                case nucleo::EditKind::Kept:
                    text << "  " << line.beforeText << "\n";
                    break;
                case nucleo::EditKind::Removed:
                    text << paint("- " + line.beforeText, red, colors) << "\n";
                    break;
                case nucleo::EditKind::Added:
                    text << paint("+ " + line.afterText, green, colors) << "\n";
                    break;
                case nucleo::EditKind::Changed: {
                    text << paint( "~", yellow, colors) << " ";
                    bool firstWord = true;
                    for (const nucleo::WordEdit &word: line.words) {
                        if (!firstWord) {
                            text << " ";
                        }
                        text << formatWord(word, colors);
                        firstWord = false;
                    }
                    text << "\n";
                    break;
                }
            }
        }

        return text.str();
    }
}
