#include <exception>
#include <iostream>
#include <unistd.h>

#include "estrutura/alinhamento/NeedlemanWunschAligner.hpp"
#include "estrutura/nucleo/AlignmentDiffer.hpp"
#include "estrutura/terminal/TerminalUI.hpp"
#include "estrutura/terminal/Colors.hpp"

using estrutura::alinhamento::NeedlemanWunschAligner;
using estrutura::nucleo::AlignmentDiffer;
using estrutura::terminal::TerminalUI;
using estrutura::terminal::Colors;

int main() {
    try {
        NeedlemanWunschAligner aligner;
        AlignmentDiffer differ(aligner);
        const Colors colors = isatty(STDOUT_FILENO) ? Colors::On : Colors::Off;
        TerminalUI terminal(differ, std::cin, std::cout, colors);
        if (isatty(STDIN_FILENO)) {
            std::cout << "Version Engine: digite ajuda para ver os comandos.\n";
        }
        terminal.run();
    } catch (const std::exception &e) {
        std::cerr << "Erro: " << e.what() << '\n';
        return 1;
    }
    return 0;
}