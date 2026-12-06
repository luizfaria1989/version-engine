#include "LinePairingProblem.hpp"

#include "estrutura/NotImplemented.hpp"

namespace estrutura::nucleo {
    LinePairingProblem::LinePairingProblem(const int removedCount, const int addedCount)
        : removedCount(removedCount), addedCount(addedCount),
          pairable(static_cast<std::size_t>(removedCount) * static_cast<std::size_t>(addedCount), false) {
    }

    void LinePairingProblem::markPairable(const int removedCount, const int addedCount) {}

    int LinePairingProblem::lengthX() const { return removedCount; }
    int LinePairingProblem::lengthY() const { return addedCount; }

    int LinePairingProblem::pairCost(int xIndex, int yIndex) const {
        notImplemented("LinePairingProblem::pairCost", xIndex, yIndex);
    }

    int LinePairingProblem:: unmatchedXCost(int xIndex) const {
        notImplemented("LinePairingProblem::unmatchedXCost", xIndex);
    }

    int LinePairingProblem::unmatchedYCost(int yIndex) const {
        notImplemented("LinePairingProblem::unmatchedYCost", yIndex);
    }
}
