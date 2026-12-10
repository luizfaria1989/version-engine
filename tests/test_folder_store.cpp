#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include "estrutura/adaptadores/FolderVersionStore.hpp"
#include "estrutura/nucleo/Version.hpp"

using estrutura::adaptadores::FolderVersionStore;
using estrutura::nucleo::Version;

using testing::IsEmpty;
using testing::ElementsAre;
using testing::Field;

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
        const std::string nome = testing::UnitTest::GetInstance()->current_test_info()->name();
        return std::filesystem::temp_directory_path() / ("version-engine-" + nome);
    }

    void apagarPasta() const {
        std::error_code erro;
        std::filesystem::remove_all(root, erro);
    }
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
                ElementsAre(AllOf(Field(&Version::number, 1), Field(&Version::message, "primeira versão"), Field(&
                    Version::createdAt, "2026-12-09 14:14"), Field(&Version::text, "the city sleeps"))));
}
