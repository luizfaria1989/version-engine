#include <filesystem>
#include <string>
#include <system_error>
#include <vector>
#include <algorithm>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "estrutura/adaptadores/FolderVersionStore.hpp"
#include "estrutura/nucleo/Version.hpp"

using estrutura::adaptadores::FolderVersionStore;
using estrutura::nucleo::Version;

using testing::IsEmpty;
using testing::ElementsAre;
using testing::Field;
using testing::AllOf;

class FolderVersionStoreTest : public testing::Test {
protected:
    const std::filesystem::path root = pastaDoTeste();

    void SetUp() override {
        apagarPasta();
    }

    void TearDown() override {
        apagarPasta();
    }

private:
    static std::filesystem::path pastaDoTeste() {
        std::string nome = testing::UnitTest::GetInstance()->current_test_info()->name();
        std::replace(nome.begin(), nome.end(), '/', '-');
        return std::filesystem::temp_directory_path() / ("version-engine-" + nome);
    }

    void apagarPasta() const {
        std::error_code erro;
        std::filesystem::remove_all(root, erro);
    }
};

class TextoIdenticoTest : public FolderVersionStoreTest,
                          public testing::WithParamInterface<std::string> {
};


TEST_F(FolderVersionStoreTest, ConstrutorCriaAPasta) {
    ASSERT_FALSE(std::filesystem::exists(root));

    const FolderVersionStore store{root};

    EXPECT_TRUE(std::filesystem::is_directory(root));
}

TEST_F(FolderVersionStoreTest, DocumentoDesconhecidoNaoTemVersoes) {
    const FolderVersionStore store{root};

    EXPECT_THAT(store.versions("desconhecido"), IsEmpty());
}

TEST_F(FolderVersionStoreTest, GravaELeDeVolta) {
    Version versao;
    versao.number = 1;
    versao.message = "primeira versão";
    versao.createdAt = "2026-12-09 14:14";
    versao.text = "the city sleeps";

    FolderVersionStore store{root};

    store.append("letra", versao);

    EXPECT_THAT(store.versions("letra"),
                ElementsAre(AllOf(Field(&Version::number, 1),
                    Field(&Version::message, "primeira versão"),
                    Field(&
                    Version::createdAt, "2026-12-09 14:14"),
                    Field(&Version::text, "the city sleeps"))));
}

TEST_F(FolderVersionStoreTest, MensagemComQuebraDeLinhaVoltaInteira) {
    Version versao;
    versao.number = 1;
    versao.message = "troquei o refrão\ne o segundo verso";
    versao.createdAt = "2026-12-09 14:14";
    versao.text = "the city sleeps";

    FolderVersionStore store{root};

    store.append("letra", versao);

    ElementsAre(Field(&Version::message, "troquei o refrão\ne o segundo verso"));
}

TEST_F(FolderVersionStoreTest, ArmazenamentoNovoEnxergaVersoesAntigas) {
    Version versao;
    versao.number = 1;
    versao.message = "primeira versão";
    versao.createdAt = "2026-12-09 14:14";
    versao.text = "the city sleeps";

    FolderVersionStore store{root};

    store.append("letra", versao);

    FolderVersionStore secondStore{root};

    EXPECT_THAT(secondStore.versions("letra"),
            ElementsAre(AllOf(Field(&Version::number, 1),
                Field(&Version::message, "primeira versão"),
                Field(&
                Version::createdAt, "2026-12-09 14:14"),
                Field(&Version::text, "the city sleeps"))));
}

TEST_P(TextoIdenticoTest, VoltaByteAByte) {
    Version versao;
    versao.number = 1;
    versao.message = "primeira versao";
    versao.createdAt = "2026-12-09 14:14";
    versao.text = GetParam();

    FolderVersionStore store{root};

    store.append("letra", versao);

    const std::vector<Version> lidas = store.versions("letra");

    ASSERT_EQ(lidas.size(), 1u);
    EXPECT_EQ(lidas[0].text, GetParam());
}

INSTANTIATE_TEST_SUITE_P(Textos, TextoIdenticoTest,
                         testing::Values("sem quebra no fim", "com quebra no fim\n", "",
                             "coração, ação e pão\n", "linha do windows\r\n"));
