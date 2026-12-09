#include <optional>
#include <string>
#include <vector>
#include <stdexcept>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "estrutura/nucleo/TextDiff.hpp"
#include "estrutura/nucleo/Version.hpp"
#include "estrutura/nucleo/VersionHistory.hpp"
#include "estrutura/alinhamento/NeedlemanWunschAligner.hpp"
#include "estrutura/nucleo/AlignmentDiffer.hpp"
#include "estrutura/nucleo/LineEdit.hpp"
#include "estrutura/nucleo/EditKind.hpp"

#include "MemoryVersionStore.hpp"
#include "Mocks.hpp"

using estrutura::nucleo::TextDiff;
using estrutura::nucleo::Version;
using estrutura::nucleo::VersionHistory;
using estrutura::alinhamento::NeedlemanWunschAligner;
using estrutura::nucleo::AlignmentDiffer;
using estrutura::nucleo::LineEdit;
using estrutura::nucleo::EditKind;

using mocks::MockClock;
using testing::NiceMock;
using testing::Return;
using testing::ElementsAre;
using testing::Field;
using testing::AllOf;
using testing::ThrowsMessage;
using testing::HasSubstr;
using testing::SizeIs;
using testing::Each;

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

TEST_F(VersionHistoryTest, DiffEntreVersoesMostraVersoTrocado) {
    history.save("letra", "the city sleeps", "primeira versão");

    history.save("letra", "the city never sleeps", "segunda versão");

    const TextDiff mudancas = history.diff("letra", 1, 2);

    ASSERT_EQ(mudancas.lines.size(), 1u);
    EXPECT_EQ(mudancas.lines[0].kind, EditKind::Changed);
    EXPECT_EQ(mudancas.lines[0].beforeText, "the city sleeps");
    EXPECT_EQ(mudancas.lines[0].afterText, "the city never sleeps");
}

TEST_F(VersionHistoryTest, DiffComVersaoInexistenteLancaExcecao) {
    history.save("letra", "the city sleeps", "primeira versão");

    const auto chamada = [&] { static_cast<void>(history.diff("letra", 1, 42)); };

    EXPECT_THAT(chamada, ThrowsMessage<std::out_of_range>(HasSubstr("42")));
}

TEST_F(VersionHistoryTest, ComparaComAUltimaVersao) {
    history.save("letra", "the city sleeps", "primeira versão");

    history.save("letra", "the city never sleeps", "segunda versão");

    const TextDiff mudancas = history.changesSinceLatest("letra", "the city never sleeps\nand dreams");

    ASSERT_EQ(mudancas.lines.size(), 2u);

    EXPECT_EQ(mudancas.lines[0].kind, EditKind::Kept);
    EXPECT_EQ(mudancas.lines[1].kind, EditKind::Added);
}

TEST_F(VersionHistoryTest, SemNenhumaVersaoTudoEhAdded) {
    const TextDiff mudancas = history.changesSinceLatest("nova", "a\nb");

    EXPECT_THAT(mudancas.lines, AllOf(SizeIs(2), Each(Field(&LineEdit::kind, EditKind::Added))));
}

TEST_F(VersionHistoryTest, RestoreUmViraVersao3) {
    history.save("letra", "the city sleeps", "primeira versão");
    history.save("letra", "the city never sleeps", "segunda versão");

    const std::optional<Version> restaurada = history.restore("letra", 1);

    ASSERT_TRUE(restaurada.has_value());
    EXPECT_EQ(restaurada->number, 3);
    EXPECT_EQ(restaurada->text, "the city sleeps");
    EXPECT_EQ(restaurada->message, "restaura a versão 1");

    EXPECT_EQ(history.versions("letra").size(), 3u);
}

TEST_F(VersionHistoryTest, RestaurarAUltimaVersaoNaoCriaNada) {
    history.save("letra", "the city sleeps", "primeira versão");

    const std::optional<Version> restaurada = history.restore("letra", 1);

    EXPECT_FALSE(restaurada.has_value());
}

TEST_F(VersionHistoryTest, DoisDocumentosNaoSeMisturam) {
    history.save("verso", "the city sleeps", "primeira versão do verso");

    history.save("verso", "the city never sleeps", "segunda versão do verso");

    const std::optional<Version> refrao = history.save("refrao", "the city always sleeps", "primeira versão do refrao");

    ASSERT_TRUE(refrao.has_value());

    EXPECT_EQ(refrao->number, 1);

    EXPECT_THAT(history.versions("verso"), ElementsAre(Field(&Version::number, 1), Field(&Version::number, 2)));
    EXPECT_THAT(history.versions("refrao"), ElementsAre(Field(&Version::number, 1)));
}