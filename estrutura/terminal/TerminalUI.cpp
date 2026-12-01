#include "TerminalUI.hpp"
#include "estrutura/terminal/DiffFormatter.hpp"

#include <string>
#include <sstream>
#include <filesystem>
#include <fstream>
#include <optional>

#include "estrutura/NotImplemented.hpp"

namespace estrutura::terminal {
    namespace {
        std::optional<std::string> readFile(const std::filesystem::path &path) {

            std::error_code error;
            if (!std::filesystem::is_regular_file(path, error)) {
                return std::nullopt;
            }

            std::ifstream file(path);
            if (!file) { return std::nullopt; }
            std::ostringstream content;
            content << file.rdbuf();
            return content.str();
        }
    }

    TerminalUI::TerminalUI(const nucleo::IDiffer &differ, std::istream &input, std::ostream &output, const Colors colors)
        : differ(differ), input(input), output(output), colors(colors) {
    }

    void TerminalUI::run() const {
        std::string line;

        while (std::getline(input, line)) {
            std::istringstream lineStream(line);

            std::string command;
            lineStream >> command;

            if (command == "sair") { break; }

            if (command == "comparar") {
                compare(lineStream);
            } else if (command == "") {
                // linha vazia não faz nada
            } else if (command == "ajuda") {
                printHelp();
            } else {
                output << "Comando desconhecido.\n";
            }
        }
    }

    void TerminalUI::compare(std::istream &arguments) const {
        std::filesystem::path firstPath;
        std::filesystem::path secondPath;

        std::string extra;
        if (!(arguments >> firstPath >> secondPath) || arguments >> extra) {
            output << "Uso: comparar <a> <b>\n";
            return;
        }

        const std::optional<std::string> before = readFile(firstPath);
        const std::optional<std::string> after = readFile(secondPath);

        if (!before.has_value()) {
            output << "Não foi possível abrir o arquivo: " << firstPath << "\n";
        } else if (!after.has_value()) {
            output << "Não foi possível abrir o arquivo: " << secondPath << "\n";
        } else {
            output << DiffFormatter::format(differ.diff(*before, *after), colors);
        }
    }

    void TerminalUI::printHelp() const {
        output << "comparar <a> <b>	compara os arquivos a e b\n"
        << "ajuda						esta lista\n"
        << "sair						encerra\n";
    }

    void TerminalUI::printVersions(const std::vector<nucleo::Version> &versions) {
        notImplemented("TerminalUI::printVersions", versions);
    }
} // namespace estrutura::terminal