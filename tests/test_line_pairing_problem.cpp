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