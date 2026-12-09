#include "VersionHistory.hpp"

#include <string>
#include <stdexcept>

namespace estrutura::nucleo {
    VersionHistory::VersionHistory(IVersionStore &store, const IDiffer &differ, const IClock &clock)
        : store(store), differ(differ), clock(clock) {
    }

    std::optional<Version> VersionHistory::save(const std::string &document, const std::string &text, const std::string &message) {
        const std::vector<Version> savedVersions = store.versions(document);

        if (!savedVersions.empty() && savedVersions.back().text == text) {
            return std::nullopt;
        }

        const int versionNumber = savedVersions.empty() ? 1 : savedVersions.back().number + 1;

        Version version;
        version.number = versionNumber;
        version.message = message;
        version.createdAt = clock.now();
        version.text = text;

        store.append(document, version);
        return version;
    }

    std::vector<Version> VersionHistory::versions(const std::string &document) const {
        return store.versions(document);
    }

    TextDiff VersionHistory::diff(const std::string &document, const int fromVersion, const int toVersion) const {
        return differ.diff(find(document, fromVersion).text, find(document, toVersion).text);
    }

    TextDiff VersionHistory::changesSinceLatest(const std::string &document, const std::string &text) const {
        const std::vector<Version> savedVersions = store.versions(document);

        const std::string lastVersionText = savedVersions.empty() ? "" : savedVersions.back().text;

        return differ.diff(lastVersionText, text);
    }

    std::optional<Version> VersionHistory::restore(const std::string &document, const int versionNumber) {
        const std::string oldText = find(document, versionNumber).text;

        return save(document, oldText, "restaura a versão " + std::to_string(versionNumber));
    }

    std::vector<std::string> VersionHistory::documents() const {
        return store.documents();
    }

    Version VersionHistory::find(const std::string &document, const int versionNumber) const {
        for (const auto &version: versions(document)) {
            if (versionNumber == version.number) {
                return version;
            }
        }
        throw std::out_of_range("VersionHistory::find: versão " + std::to_string(versionNumber) + " não existe em " + document);
    }
} // namespace estrutura::nucleo
