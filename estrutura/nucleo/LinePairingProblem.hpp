#ifndef ESTRUTURA_NUCLEO_LINE_PAIRING_PROBLEM_H
#define ESTRUTURA_NUCLEO_LINE_PAIRING_PROBLEM_H

#include <vector>

#include "estrutura/alinhamento/IAlignmentProblem.hpp"

namespace estrutura::nucleo {
    class LinePairingProblem : public alinhamento::IAlignmentProblem {
        int removedCount;
        int addedCount;
        std::vector<bool> pairable;

    public:
        LinePairingProblem(int removedCount, int addedCount);

        void markPairable(int removedIndex, int addedIndex);

        [[nodiscard]] int lengthX() const override;
        [[nodiscard]] int lengthY() const override;
        [[nodiscard]] int pairCost(int xIndex, int yIndex) const override;
        [[nodiscard]] int unmatchedXCost(int xIndex) const override;
        [[nodiscard]] int unmatchedYCost(int yIndex) const override;
    };
}
#endif