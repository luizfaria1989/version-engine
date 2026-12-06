#include "LinePairingProblem.hpp"

#include "estrutura/NotImplemented.hpp"

#include <cstddef>

namespace estrutura::nucleo {
    namespace {
        constexpr int notPairableCost = 3;
        constexpr int unmatchedCost = 1;

        std::size_t cellIndex(const int removedIndex, const int addedIndex, const int addedCount) {
            return static_cast<std::size_t>(removedIndex) * static_cast<std::size_t>(addedCount)
                   + static_cast<std::size_t>(addedIndex);
        }
    }

    LinePairingProblem::LinePairingProblem(const int removedCount, const int addedCount)
        : removedCount(removedCount), addedCount(addedCount),
          pairable(static_cast<std::size_t>(removedCount) * static_cast<std::size_t>(addedCount), false) {
    }

    void LinePairingProblem::markPairable(const int removedIndex, const int addedIndex) {
        pairable.at(cellIndex(removedIndex, addedIndex, addedCount)) = true;
    }

    int LinePairingProblem::lengthX() const { return removedCount; }
    int LinePairingProblem::lengthY() const { return addedCount; }

    int LinePairingProblem::pairCost(int xIndex, int yIndex) const {
        return pairable.at(cellIndex(xIndex, yIndex, addedCount)) ? 0 : notPairableCost;
    }

    int LinePairingProblem:: unmatchedXCost(int xIndex) const {
        notImplemented("LinePairingProblem::unmatchedXCost", xIndex);
    }

    int LinePairingProblem::unmatchedYCost(int yIndex) const {
        notImplemented("LinePairingProblem::unmatchedYCost", yIndex);
    }
}
