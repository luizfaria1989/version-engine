#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "estrutura/alinhamento/Alignment.hpp"
#include "estrutura/alinhamento/AlignmentColumn.hpp"
#include "estrutura/alinhamento/NeedlemanWunschAligner.hpp"
#include "estrutura/nucleo/LinePairingProblem.hpp"

using estrutura::alinhamento::Alignment;
using estrutura::alinhamento::AlignmentColumn;
using estrutura::alinhamento::NeedlemanWunschAligner;
using estrutura::nucleo::LinePairingProblem;

TEST(LinePairingProblem, TamanhosSaoOsDoBloco) {
    const LinePairingProblem problem(2, 3);

    EXPECT_EQ(problem.lengthX(), 2);
    EXPECT_EQ(problem.lengthY(), 3);
}

TEST(LinePairingProblem, SoOParMarcadoSaiDeGraca) {
    LinePairingProblem problem(2, 3);

    problem.markPairable(0, 2);

    for (int removida = 0; removida < 2; removida++) {
        for (int adicionada = 0; adicionada < 3; adicionada++ ) {
            SCOPED_TRACE("par " + std::to_string(removida) + ", " + std::to_string(adicionada));
            const int esperado = (removida == 0 && adicionada == 2) ? 0 : 3;
            EXPECT_EQ(problem.pairCost(removida, adicionada), esperado);
        }
    }
}

TEST(LinePairingProblem, LinhaSemParCustaUm) {
    const LinePairingProblem problem(2, 3);

    EXPECT_EQ(problem.unmatchedXCost(1), 1);
    EXPECT_EQ(problem.unmatchedYCost(1), 1);
}

TEST(LinePairingProblem, ONeedlemanWunschPareiaAsParecidasMesmoDeslocadas) {
    LinePairingProblem problem(2, 3);
    problem.markPairable(0, 1);
    problem.markPairable(1, 2);

    const Alignment alinhamento = NeedlemanWunschAligner().align(problem);

    EXPECT_EQ(alinhamento.cost, 1);
    const std::vector<AlignmentColumn> esperado = {{std::nullopt, 0}, {0, 1}, {1, 2}};
    EXPECT_EQ(alinhamento.columns, esperado);
}