#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "estrutura/nucleo/TextDiff.hpp"
#include "estrutura/nucleo/Version.hpp"
#include "estrutura/nucleo/VersionHistory.hpp"
#include "estrutura/alinhamento/NeedlemanWunschAligner.hpp"
#include "estrutura/nucleo/AlignmentDiffer.hpp"

#include "MemoryVersionStore.hpp"

using estrutura::nucleo::TextDiff;
using estrutura::nucleo::Version;
using estrutura::nucleo::VersionHistory;
using estrutura::alinhamento::NeedlemanWunschAligner;
using estrutura::nucleo::AlignmentDiffer;

using mocks::MockClock;
using testing::NiceMock;
using testing::Return;

class VersionHistoryTest : public testing::Test {
protected:
    static constexpr const char *agora = "2026-12-08 08:15";

    MemoryVersionStore store;
    NiceMock<MockClock> clock;
    NeedlemanWunschAligner aligner;
    AlignmentDiffer differ{aligner};
    VersionHistory history{store, differ, clock};

    VersionHistoryTest() {
        ON_CALL(clock, now()).WillByDefault(Return(agora));
    }
};

TEST_F(VersionHistoryTest, PrimeiroSaveCriaVersaoUm) {
    const std::optional<Version> salva = history.save("letra", "the city sleeps", "primeira versão");

    ASSERT_TRUE(salva.has_value());
    EXPECT_EQ(salva->number, 1);
    EXPECT_EQ(salva->text, "the city sleeps");
    EXPECT_EQ(salva->message, "primeira versão");
    EXPECT_EQ(salva->createdAt, agora);
}