#include <optional>
#include <string>
#include <vector>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "estrutura/nucleo/TextDiff.hpp"
#include "estrutura/nucleo/Version.hpp"
#include "estrutura/nucleo/VersionHistory.hpp"
#include "estrutura/alinhamento/NeedlemanWunschAligner.hpp"
#include "estrutura/nucleo/AlignmentDiffer.hpp"

#include "MemoryVersionStore.hpp"
#include "Mocks.hpp"

using estrutura::nucleo::TextDiff;
using estrutura::nucleo::Version;
using estrutura::nucleo::VersionHistory;
using estrutura::alinhamento::NeedlemanWunschAligner;
using estrutura::nucleo::AlignmentDiffer;

using mocks::MockClock;
using testing::NiceMock;
using testing::Return;
using testing::ElementsAre;
using testing::Field;
using testing::AllOf;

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

    EXPECT_EQ(store.versions("letra").size(), 1u);
}

TEST_F(VersionHistoryTest, MesmoTextoNaoCriaVersao) {
    const std::optional<Version> salva = history.save("letra", "the city sleeps", "primeira versão");

    ASSERT_TRUE(salva.has_value());

    EXPECT_CALL(clock, now()).Times(0);

    const std::optional<Version> repetida = history.save("letra", "the city sleeps", "salvei de novo");

    EXPECT_FALSE(repetida.has_value());
    EXPECT_EQ(store.versions("letra").size(), 1u);
}

TEST_F(VersionHistoryTest, TextoDiferenteViraVersaoDois) {
    history.save("letra", "the city sleeps", "primeira versão");

    const std::optional<Version> salvaVersaoDois = history.save("letra", "the city never sleeps", "segunda versão");

    ASSERT_TRUE(salvaVersaoDois.has_value());
    EXPECT_EQ(salvaVersaoDois->number, 2);

    const std::vector<Version> lista = history.versions("letra");

    EXPECT_THAT(lista, ElementsAre(AllOf(Field(&Version::number, 1), Field(&Version::text, "the city sleeps")),
                               AllOf(Field(&Version::number, 2), Field(&Version::text, "the city never sleeps"))));
}

TEST_F(VersionHistoryTest, DocumentosSaemEmOrdemAlfabetica) {
    history.save("verso", "the city sleeps", "primeira versão do verso");

    history.save("refrao", "the city never sleeps", "primeira versão do refrao");

    EXPECT_THAT(history.documents(), ElementsAre("refrao", "verso"));
}