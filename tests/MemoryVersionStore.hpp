#ifndef PROGRAMACAO_DINAMICA_G58_MEMORYVERSIONSTORE_HPP
#define PROGRAMACAO_DINAMICA_G58_MEMORYVERSIONSTORE_HPP

#include <map>
#include <string>
#include <vector>

#include "Mocks.hpp"
#include "estrutura/nucleo/IVersionStore.hpp"
#include "estrutura/nucleo/Version.hpp"

class MemoryVersionStore : public estrutura::nucleo::IVersionStore {

    std::map<std::string, std::vector<estrutura::nucleo::Version>> versionsByDocument;

public:

    void append(const std::string &document, const estrutura::nucleo::Version &version) override {
        versionsByDocument[document].push_back(version);
    }

    [[nodiscard]] std::vector<estrutura::nucleo::Version> versions(const std::string &document) const override {
        auto found = versionsByDocument.find(document);
        return found == versionsByDocument.end() ? std::vector<estrutura::nucleo::Version>{} : found->second;
    }

    [[nodiscard]] std::vector<std::string> documents() const override {
        std::vector<std::string> names;
        names.reserve(versionsByDocument.size());
        for (const auto &[name, version] : versionsByDocument) {
            names.push_back(name);
        }
        return names;
    }

};

#endif //PROGRAMACAO_DINAMICA_G58_MEMORYVERSIONSTORE_HPP