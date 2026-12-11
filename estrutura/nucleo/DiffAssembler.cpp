#include <algorithm>
#include <cstddef>

#include "DiffAssembler.hpp"
#include "estrutura/nucleo/TextSplitter.hpp"
#include "estrutura/nucleo/TokenAlignmentProblem.hpp"
#include "estrutura/alinhamento/IAligner.hpp"

namespace estrutura::nucleo {
    namespace {
        bool areSimilar(const std::vector<WordEdit> &words) {
            int keptCount = 0;
            int beforeCount = 0;
            int afterCount = 0;

            for (const WordEdit &word: words) {
                if (word.kind == EditKind::Kept) {
                    keptCount++;
                }
                if (word.kind != EditKind::Added) {
                    beforeCount++;
                }
                if (word.kind != EditKind::Removed) {
                    afterCount++;
                }
            }

            return 2 * keptCount >= std::max(beforeCount, afterCount);
        }

        LineEdit changedLine(const LineEdit &removed, const LineEdit &added, const std::vector<WordEdit> &words) {
            LineEdit changed;
            changed.kind = EditKind::Changed;
            changed.beforeIndex = removed.beforeIndex;
            changed.afterIndex = added.afterIndex;
            changed.beforeText = removed.beforeText;
            changed.afterText = added.afterText;
            changed.words = words;
            return changed;
        }

        bool hasChangedWord(const std::vector<WordEdit> &words) {
            return std::any_of(words.begin(), words.end(), [](const WordEdit &word) {
                return word.kind != EditKind::Kept;
            });
        }

        bool canPair(const std::vector<WordEdit> &words) {
            return areSimilar(words) && hasChangedWord(words);
        }

        void flushUnpaired(std::vector<LineEdit> &pendingRemoved, std::vector<LineEdit> &pendingAdded,
                           std::vector<LineEdit> &output) {
            output.insert(output.end(), pendingRemoved.begin(), pendingRemoved.end());
            output.insert(output.end(), pendingAdded.begin(), pendingAdded.end());
            pendingRemoved.clear();
            pendingAdded.clear();
        }

    } // namespace

    DiffAssembler::DiffAssembler(const alinhamento::IAligner &aligner)
        : aligner(aligner) {
    }

    TextDiff DiffAssembler::assemble(const std::vector<std::string> &beforeLines,
                                     const std::vector<std::string> &afterLines,
                                     const alinhamento::Alignment &lineAlignment) const {
        std::vector<LineEdit> lines;
        for (const alinhamento::AlignmentColumn &column: lineAlignment.columns) {
            LineEdit line;
            line.beforeIndex = column.xIndex;
            line.afterIndex = column.yIndex;

            if (column.xIndex.has_value() && column.yIndex.has_value()) {
                line.kind = EditKind::Kept;
                line.beforeText = beforeLines.at(*column.xIndex);
                line.afterText = afterLines.at(*column.yIndex);
            } else if (column.xIndex.has_value()) {
                line.kind = EditKind::Removed;
                line.beforeText = beforeLines.at(*column.xIndex);
            } else {
                line.kind = EditKind::Added;
                line.afterText = afterLines.at(*column.yIndex);
            }

            lines.push_back(line);
        }

        TextDiff result;
        std::vector<LineEdit> removedBlock;
        std::vector<LineEdit> addedBlock;

        for (const LineEdit &line: lines) {
            if (line.kind == EditKind::Removed) {
                removedBlock.push_back(line);
            } else if (line.kind == EditKind::Added) {
                addedBlock.push_back(line);
            } else {
                closeBlock(removedBlock, addedBlock, result.lines);
                result.lines.push_back(line);
            }
        }
        closeBlock(removedBlock, addedBlock, result.lines);

        return result;
    }

    LinePairingProblem DiffAssembler::pairingFor(const std::vector<LineEdit> &removed, const std::vector<LineEdit> &added) const {
        const int removedCount = static_cast<int>(removed.size());
        const int addedCount = static_cast<int>(added.size());

        LinePairingProblem pairing(removedCount, addedCount);
        for (int removedIndex = 0; removedIndex < removedCount; removedIndex++) {
            for (int addedIndex = 0; addedIndex < addedCount; addedIndex++) {
                if (canPair(wordEdits(removed[removedIndex].beforeText, added[addedIndex].afterText))) {
                    pairing.markPairable(removedIndex, addedIndex);
                }
            }
        }
        return pairing;
    }

    void DiffAssembler::closeBlock(std::vector<LineEdit> &removed, std::vector<LineEdit> &added,
                                   std::vector<LineEdit> &output) const {
        if (removed.empty() || added.empty()) {
            flushUnpaired(removed, added, output);
            return;
        }

        const LinePairingProblem pairing = pairingFor(removed, added);

        std::vector<LineEdit> pendingRemoved;
        std::vector<LineEdit> pendingAdded;

        for (const alinhamento::AlignmentColumn &column: aligner.align(pairing).columns) {
            if (column.xIndex.has_value() && column.yIndex.has_value()) {
                const LineEdit &before = removed[*column.xIndex];
                const LineEdit &after = added[*column.yIndex];

                flushUnpaired(pendingRemoved, pendingAdded, output);
                output.push_back(changedLine(before, after, wordEdits(before.beforeText, after.afterText)));
            } else if (column.xIndex.has_value()) {
                pendingRemoved.push_back(removed[*column.xIndex]);
            } else {
                pendingAdded.push_back(added[*column.yIndex]);
            }
        }
        flushUnpaired(pendingRemoved, pendingAdded, output);

        removed.clear();
        added.clear();
    }

    std::vector<WordEdit> DiffAssembler::wordEdits(const std::string &beforeLine, const std::string &afterLine) const {
        const std::vector<std::string> beforeWords = TextSplitter::words(beforeLine);
        const std::vector<std::string> afterWords = TextSplitter::words(afterLine);


        const TokenAlignmentProblem wordProblem = TokenAlignmentProblem::forWords(beforeWords, afterWords);

        const alinhamento::Alignment wordAlignment = aligner.align(wordProblem);

        std::vector<WordEdit> result;

        for (const alinhamento::AlignmentColumn &column: wordAlignment.columns) {
            WordEdit wordEdit;

            if (column.xIndex.has_value() && column.yIndex.has_value()) {
                wordEdit.before = beforeWords.at(*column.xIndex);
                wordEdit.after = afterWords.at(*column.yIndex);
                wordEdit.kind = wordEdit.before == wordEdit.after ? EditKind::Kept : EditKind::Changed;
            } else if (column.xIndex.has_value()) {
                wordEdit.kind = EditKind::Removed;
                wordEdit.before = beforeWords.at(*column.xIndex);
            } else {
                wordEdit.kind = EditKind::Added;
                wordEdit.after = afterWords.at(*column.yIndex);
            }

            result.push_back(wordEdit);
        }

        return result;
    }
} // namespace estrutura::nucleo