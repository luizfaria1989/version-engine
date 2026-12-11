#include "FolderVersionStore.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>

namespace estrutura::adaptadores {
    namespace {
        std::string fileStem(const int number) {
            std::ostringstream name;
            name << std::setw(4) << std::setfill('0') << number;
            return name.str();
        }

        std::string readWholeFile(const std::filesystem::path &path) {
            std::ifstream file(path, std::ios::binary);
            std::ostringstream buffer;
            buffer << file.rdbuf();
            return buffer.str();
        }

        void requireValidName(const std::string &document) {
            const bool invalid = document.empty() || document == "." || document == ".."
                                 || document.find('/') != std::string::npos
                                 || document.find('\\') != std::string::npos;
            if (invalid) {
                throw std::invalid_argument("nome de documento inválido: \"" + document + "\"");
            }
        }
    } // namespace

    FolderVersionStore::FolderVersionStore(const std::filesystem::path &root)
        : root(root) {
        std::filesystem::create_directories(root);
    }

    void FolderVersionStore::append(const std::string &document, const nucleo::Version &version) {
        requireValidName(document);

        const std::filesystem::path folder = root / document;
        std::filesystem::create_directories(folder);

        const std::string stem = fileStem(version.number);

        std::ofstream textFile(folder / (stem + ".txt"), std::ios::binary);
        textFile << version.text;

        std::ofstream metaFile(folder / (stem + ".meta"));
        metaFile << version.createdAt << '\n' << version.message << '\n';
    }

    std::vector<nucleo::Version> FolderVersionStore::versions(const std::string &document) const {
        requireValidName(document);

        const std::filesystem::path folder = root / document;
        if (!std::filesystem::exists(folder)) {
            return {};
        }

        std::vector<nucleo::Version> found;
        for (const auto &entry: std::filesystem::directory_iterator(folder)) {
            if (entry.path().extension() != ".txt") {
                continue;
            }

            std::filesystem::path metaPath = entry.path();
            metaPath.replace_extension(".meta");
            std::ifstream metaFile(metaPath);

            nucleo::Version version;
            version.number = std::stoi(entry.path().stem().string());
            version.text = readWholeFile(entry.path());
            std::getline(metaFile, version.createdAt);

            std::ostringstream rest;
            rest << metaFile.rdbuf();

            version.message = rest.str();

            if (!version.message.empty() && version.message.back() == '\n') {
                version.message.pop_back();
            }

            found.push_back(version);
        }

        std::sort(found.begin(), found.end(), [](const nucleo::Version &a, const nucleo::Version &b) {
            return a.number < b.number;
        });

        return found;
    }

    std::vector<std::string> FolderVersionStore::documents() const {
        std::vector<std::string> names;

        for (const auto &entry: std::filesystem::directory_iterator(root)) {
            if (!entry.is_directory()) {
                continue;
            }
            names.push_back(entry.path().filename().string());
        }

        std::sort(names.begin(), names.end());

        return names;
    }
} // namespace estrutura::adaptadores
