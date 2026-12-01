#include <string>

#include <gtest/gtest.h>

#include "estrutura/nucleo/TextDiff.hpp"
#include "estrutura/terminal/DiffFormatter.hpp"
#include "estrutura/terminal/Colors.hpp"

using estrutura::nucleo::EditKind;
using estrutura::nucleo::LineEdit;
using estrutura::nucleo::TextDiff;
using estrutura::nucleo::WordEdit;
using estrutura::terminal::DiffFormatter;
using estrutura::terminal::Colors;

namespace  {
    LineEdit linha(const EditKind kind, const std::string &antes, const std::string &depois) {
        LineEdit edit;
        edit.kind = kind;
        edit.beforeText = antes;
        edit.afterText = depois;
        return edit;
    }

    WordEdit palavra(const EditKind kind, const std::string &antes, const std::string &depois) {
        WordEdit edit;
        edit.kind = kind;
        edit.before = antes;
        edit.after = depois;
        return edit;
    }

    const std::string vermelho = "\033[31m";
    const std::string verde = "\033[32m";
    const std::string amarelo = "\033[33m";
    const std::string semCor = "\033[0m";

}

TEST(DiffFormatter, ApagadaComMenosEAdicionadaComMais) {
    TextDiff diff;
    diff.lines = {linha(EditKind::Kept, "a", "a"),
                     linha(EditKind::Removed, "b", ""),
                     linha(EditKind::Added, "", "c")};

    EXPECT_EQ(DiffFormatter::format(diff), "  a\n- b\n+ c\n");
}

TEST(DiffFormatter, LinhaMantidaComDoisEspaços) {
    TextDiff diff;
    diff.lines = {linha(EditKind::Kept, "a", "a"),
                    linha(EditKind::Added, "", "b")};

    EXPECT_EQ(DiffFormatter::format(diff), "  a\n+ b\n");
}

TEST(DiffFormatter, TrocadaMostraAsPalavras) {
    LineEdit trocada = linha(EditKind::Changed, "I count one", "I count two");
    trocada.words = {
        palavra(EditKind::Kept, "I", "I"),
        palavra(EditKind::Kept, "count", "count"),
        palavra(EditKind::Changed, "one", "two")
    };

    TextDiff diff;
    diff.lines = {trocada};

    EXPECT_EQ(DiffFormatter::format(diff), "~ I count [-one-]{+two+}\n");
}

TEST(DiffFormatter, PalavraApagadaEAdicionada) {
    LineEdit trocada = linha(EditKind::Changed, "a b", "a c");
    trocada.words = {
        palavra(EditKind::Kept, "a", "a"),
        palavra(EditKind::Removed, "b", ""),
        palavra(EditKind::Added, "", "c")
    };

    TextDiff diff;
    diff.lines = {trocada};

    EXPECT_EQ(DiffFormatter::format(diff), "~ a [-b-] {+c+}\n");
}

TEST(DiffFormatter, DiffIdenticoAvisa) {
    TextDiff diff;
    diff.lines = {linha(EditKind::Kept, "a", "a")};

    EXPECT_EQ(DiffFormatter::format(diff), "Os arquivos são iguais.\n");
}

TEST(DiffFormatter, ApagadaEmVermelhoComCor) {
    TextDiff diff;
    diff.lines = {linha(EditKind::Removed, "b", "")};

    EXPECT_EQ(DiffFormatter::format(diff, Colors::On), vermelho + "- b" + semCor + "\n");
}

TEST(DiffFormatter, AdicionadaEmVerdeComCor) {
    TextDiff diff;
    diff.lines = {linha(EditKind::Added, "", "c")};

    EXPECT_EQ(DiffFormatter::format(diff, Colors::On), verde + "+ c" + semCor + "\n");
}

TEST(DiffFormatter, TrocadaComSinalAmarelo) {
    LineEdit trocada = linha(EditKind::Changed, "I count one", "I count two");
    trocada.words = {
        palavra(EditKind::Kept, "I", "I"),
        palavra(EditKind::Kept, "count", "count"),
        palavra(EditKind::Changed, "one", "two")
    };

    TextDiff diff;
    diff.lines = {trocada};

    EXPECT_EQ(DiffFormatter::format(diff, Colors::On),
        amarelo + "~" + semCor + " I count " + vermelho + "[-one-]" + semCor + verde + "{+two+}" + semCor + "\n");
}

TEST(DiffFormatter, PalavraApagadaEAdicionadaComCor) {
    LineEdit trocada = linha(EditKind::Changed, "a b", "a c");
    trocada.words = {
        palavra(EditKind::Kept, "a", "a"),
        palavra(EditKind::Removed, "b", ""),
        palavra(EditKind::Added, "", "c")
    };

    TextDiff diff;
    diff.lines = {trocada};

    EXPECT_EQ(DiffFormatter::format(diff, Colors::On),
        amarelo + "~" + semCor + " a " + vermelho +  "[-b-]" + semCor + " " + verde + "{+c+}" + semCor + "\n");
}

TEST(DiffFormatter, MantidaEAvisoFicaSemCor) {
    TextDiff comMudanca;
    comMudanca.lines = {linha(EditKind::Kept, "a", "a"),
        linha(EditKind::Added, "", "b")};
    TextDiff identico;
    identico.lines = {linha(EditKind::Kept, "a", "a")};

    EXPECT_EQ(DiffFormatter::format(comMudanca, Colors::On),
        "  a\n" + verde + "+ b" + semCor + "\n");
    EXPECT_EQ(DiffFormatter::format(identico, Colors::On),
        "Os arquivos são iguais.\n");
}
