#include <filesystem>
#include <string>
#include <system_error>
#include <vector>
#include <algorithm>
#include <fstream>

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
    static constexpr const char *mensagemDeExemplo = "primeira versão";
    static constexpr const char *dataDeExemplo = "2026-12-09 14:14";

    static Version versao(const int numero, const std::string &texto) {
        Version nova;
        nova.number = numero;
        nova.message = mensagemDeExemplo;
        nova.createdAt = dataDeExemplo;
        nova.text = texto;
        return nova;
    }

    static auto ehVersao(const int numero, const std::string &texto) {
        return AllOf(Field("number", &Version::number, numero),
                     Field("message", &Version::message, mensagemDeExemplo),
                     Field("createdAt", &Version::createdAt, dataDeExemplo),
                     Field("text", &Version::text, texto));
    }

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

class NomeInvalidoTest : public FolderVersionStoreTest, public testing::WithParamInterface<std::string> {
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
    FolderVersionStore store{root};
    store.append("letra", versao(1, "the city sleeps"));

    EXPECT_THAT(store.versions("letra"), ElementsAre(ehVersao(1, "the city sleeps")));
}

TEST_F(FolderVersionStoreTest, MensagemComQuebraDeLinhaVoltaInteira) {
    FolderVersionStore store{root};

    Version comQuebra = versao(1, "the city sleeps");
    comQuebra.message = "troquei o refrão\ne o segundo verso";

    store.append("letra", comQuebra);

    EXPECT_THAT(store.versions("letra"), ElementsAre(Field(&Version::message, "troquei o refrão\ne o segundo verso")));
}

TEST_F(FolderVersionStoreTest, ArmazenamentoNovoEnxergaVersoesAntigas) {
    {
        FolderVersionStore store{root};
        store.append("letra", versao(1, "the city sleeps"));
    }

    const FolderVersionStore reaberto{root};

    EXPECT_THAT(reaberto.versions("letra"), ElementsAre(ehVersao(1, "the city sleeps")));
}

TEST_F(FolderVersionStoreTest, VersoesSaemEmOrdemDeNumero) {
    FolderVersionStore store{root};

    for (const int numero: {7, 3, 12, 1, 10, 2}) {
        store.append("letra", versao(numero, "the city sleeps"));
    }

    std::vector<int> numeros;

    for (const Version &lida: store.versions("letra")) {
        numeros.push_back(lida.number);
    }

    EXPECT_THAT(numeros, ElementsAre(1, 2, 3, 7, 10, 12));
}

TEST_F(FolderVersionStoreTest, DocumentosSaemEmOrdemAlfabetica) {
    FolderVersionStore store{root};

    store.append("verso", versao(1, "the city sleeps"));

    store.append("refrao", versao(1, "the city sleeps"));

    store.append("ponte", versao(1, "the city sleeps"));

    std::ofstream(root / ".DS_Store");

    EXPECT_THAT(store.documents(), ElementsAre("ponte", "refrao", "verso"));
}

TEST_F(FolderVersionStoreTest, NomeComAcentoEEspacoFunciona) {
    FolderVersionStore store{root};

    store.append("meu refrão", versao(1, "the city sleeps"));

    EXPECT_THAT(store.versions("meu refrão"), ElementsAre(ehVersao(1, "the city sleeps")));
    EXPECT_THAT(store.documents(), ElementsAre("meu refrão"));
}

TEST_P(TextoIdenticoTest, VoltaByteAByte) {
    FolderVersionStore store{root};

    store.append("letra", versao(1, GetParam()));

    const std::vector<Version> lidas = store.versions("letra");

    ASSERT_EQ(lidas.size(), 1u);
    EXPECT_EQ(lidas[0].text, GetParam());
}

TEST_P(NomeInvalidoTest, NomeInvalidoLancaErro) {
    FolderVersionStore store{root};

    EXPECT_THROW(store.append(GetParam(), versao(1, "the city sleeps")), std::invalid_argument);

    EXPECT_THROW(static_cast<void>(store.versions(GetParam())), std::invalid_argument);
}

INSTANTIATE_TEST_SUITE_P(Textos, TextoIdenticoTest,
                         testing::Values("sem quebra no fim", "com quebra no fim\n", "",
                             "coração, ação e pão\n", "linha do windows\r\n"));

INSTANTIATE_TEST_SUITE_P(Nomes, NomeInvalidoTest, testing::Values("", ".", "..", "../fora", "a/b", "a\\b"));
