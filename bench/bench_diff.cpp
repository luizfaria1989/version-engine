// Benchmark do diff: mede o Needleman–Wunsch e o compara com a força bruta.

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iomanip>
#include <iostream>
#include <limits>
#include <optional>
#include <random>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#include "estrutura/alinhamento/Alignment.hpp"
#include "estrutura/alinhamento/IAlignmentProblem.hpp"
#include "estrutura/alinhamento/NeedlemanWunschAligner.hpp"
#include "estrutura/nucleo/AlignmentDiffer.hpp"
#include "estrutura/nucleo/EditKind.hpp"
#include "estrutura/nucleo/LineEdit.hpp"
#include "estrutura/nucleo/TextDiff.hpp"
#include "estrutura/nucleo/TokenAlignmentProblem.hpp"

using estrutura::alinhamento::IAlignmentProblem;
using estrutura::alinhamento::NeedlemanWunschAligner;
using estrutura::nucleo::AlignmentDiffer;
using estrutura::nucleo::EditKind;
using estrutura::nucleo::LineEdit;
using estrutura::nucleo::TextDiff;
using estrutura::nucleo::TokenAlignmentProblem;

namespace {

const std::filesystem::path pastaDeResultados = "bench/resultados";
const std::filesystem::path pastaDeExemplos = "exemplos";

volatile int sumidouro = 0;

using Relogio = std::chrono::steady_clock;

double medianaEmMs(const int repeticoes, const std::function<void()>& funcao) {
	std::vector<double> tempos;
	for (int rodada = 0; rodada < repeticoes; ++rodada) {
		const auto inicio = Relogio::now();
		funcao();
		const auto fim = Relogio::now();
		tempos.push_back(std::chrono::duration<double, std::milli>(fim - inicio).count());
	}
	std::sort(tempos.begin(), tempos.end());
	return tempos[tempos.size() / 2];
}

std::string comPontos(const std::int64_t valor) {
	std::string digitos = std::to_string(valor);
	for (int posicao = static_cast<int>(digitos.size()) - 3; posicao > 0; posicao -= 3) {
		digitos.insert(static_cast<std::size_t>(posicao), ".");
	}
	return digitos;
}

std::string comVirgula(const double valor, const int casas) {
	std::ostringstream texto;
	texto << std::fixed << std::setprecision(casas) << valor;
	std::string resultado = texto.str();
	std::replace(resultado.begin(), resultado.end(), '.', ',');
	return resultado;
}

std::string vezes(const double razao) {
	return razao < 10 ? comVirgula(razao, 1) : comPontos(static_cast<std::int64_t>(razao));
}

std::string juntarLinhas(const std::vector<std::string>& linhas) {
	std::string texto;
	for (std::size_t posicao = 0; posicao < linhas.size(); ++posicao) {
		if (posicao > 0) {
			texto += '\n';
		}
		texto += linhas[posicao];
	}
	return texto;
}

std::optional<std::string> lerArquivo(const std::filesystem::path& caminho) {
	std::ifstream arquivo(caminho);
	if (!arquivo) {
		return std::nullopt;
	}
	std::ostringstream conteudo;
	conteudo << arquivo.rdbuf();
	return conteudo.str();
}

struct ParDeRascunhos {
	std::vector<std::string> antes;
	std::vector<std::string> depois;
};

ParDeRascunhos rascunhosComMudancas(const int quantidade, const int mudancas) {
	ParDeRascunhos par;
	for (int numero = 0; numero < quantidade; ++numero) {
		par.antes.push_back("linha " + std::to_string(numero) + " do rascunho");
	}
	par.depois = par.antes;
	const int passo = quantidade / (mudancas + 1);
	for (int mudanca = 1; mudanca <= mudancas; ++mudanca) {
		par.depois[static_cast<std::size_t>(mudanca * passo)] += " editada";
	}
	return par;
}

std::vector<std::string> letrasSorteadas(const int tamanho, std::mt19937& sorteio) {
	std::vector<std::string> letras;
	for (int posicao = 0; posicao < tamanho; ++posicao) {
		letras.emplace_back(1, static_cast<char>('a' + sorteio() % 4));
	}
	return letras;
}

bool diffRemontaAsVersoes(const TextDiff& diff, const ParDeRascunhos& par) {
	std::vector<std::string> antes;
	std::vector<std::string> depois;
	for (const LineEdit& linha : diff.lines) {
		if (linha.kind != EditKind::Added) {
			antes.push_back(linha.beforeText);
		}
		if (linha.kind != EditKind::Removed) {
			depois.push_back(linha.afterText);
		}
	}
	return antes == par.antes && depois == par.depois;
}

int forcaBruta(const IAlignmentProblem& problem, const int xPrefixLength, const int yPrefixLength, std::int64_t& chamadas) {
	++chamadas;
	if (xPrefixLength == 0 && yPrefixLength == 0) {
		return 0;
	}

	int melhor = std::numeric_limits<int>::max();
	if (xPrefixLength > 0 && yPrefixLength > 0) {
		melhor = std::min(melhor, problem.pairCost(xPrefixLength - 1, yPrefixLength - 1)
		                          + forcaBruta(problem, xPrefixLength - 1, yPrefixLength - 1, chamadas));
	}
	if (xPrefixLength > 0) {
		melhor = std::min(melhor, problem.unmatchedXCost(xPrefixLength - 1)
		                          + forcaBruta(problem, xPrefixLength - 1, yPrefixLength, chamadas));
	}
	if (yPrefixLength > 0) {
		melhor = std::min(melhor, problem.unmatchedYCost(yPrefixLength - 1)
		                          + forcaBruta(problem, xPrefixLength, yPrefixLength - 1, chamadas));
	}
	return melhor;
}

bool forcaBrutaContraTabela(const NeedlemanWunschAligner& aligner, const int tamanhoMaximo) {
	std::cout << "## Força bruta contra a tabela\n\n"
	          << "Duas sequências de n letras sorteadas, com troca e lacuna custando 1.\n\n"
	          << "| n | Chamadas da força bruta | Força bruta (ms) | Tabela (ms) | Vezes mais lenta |\n"
	          << "| --: | --: | --: | --: | --: |\n";

	std::ofstream csv(pastaDeResultados / "forca_bruta.csv");
	csv << "n,chamadas,forca_bruta_ms,tabela_ms\n";

	std::mt19937 sorteio(58);
	for (int tamanho = 2; tamanho <= tamanhoMaximo; ++tamanho) {
		const TokenAlignmentProblem problem = TokenAlignmentProblem::forWords(letrasSorteadas(tamanho, sorteio),
		                                                                      letrasSorteadas(tamanho, sorteio));

		std::int64_t chamadas = 0;
		const int custoDaForcaBruta = forcaBruta(problem, tamanho, tamanho, chamadas);
		if (custoDaForcaBruta != aligner.align(problem).cost) {
			std::cerr << "ERRO: com n = " << tamanho << ", a força bruta e a tabela deram custos diferentes\n";
			return false;
		}

		const int repeticoesDaForcaBruta = tamanho <= 9 ? 5 : 1;
		const double forcaBrutaMs = medianaEmMs(repeticoesDaForcaBruta, [&] {
			std::int64_t contador = 0;
			sumidouro = forcaBruta(problem, tamanho, tamanho, contador);
		});
		const double tabelaMs = medianaEmMs(101, [&] { sumidouro = aligner.align(problem).cost; });

		std::cout << "| " << tamanho << " | " << comPontos(chamadas) << " | " << comVirgula(forcaBrutaMs, 4)
		          << " | " << comVirgula(tabelaMs, 4) << " | " << vezes(forcaBrutaMs / tabelaMs)
		          << " |\n";
		csv << tamanho << ',' << chamadas << ',' << forcaBrutaMs << ',' << tabelaMs << '\n';
	}
	std::cout << '\n';
	return true;
}

bool tempoDoNeedlemanWunsch(const NeedlemanWunschAligner& aligner, const AlignmentDiffer& differ) {
	std::cout << "## Needleman–Wunsch: tempo e memória\n\n"
	          << "Dois rascunhos de n linhas com 10 linhas editadas. O tempo é só o alinhamento das linhas "
	             "(tabela e caminho de volta), mediana de 5 rodadas. A memória é a da tabela: (m + 1)(n + 1) inteiros.\n\n"
	          << "| Linhas (m = n) | Células da tabela | Tempo (ms) | ns por célula | Memória da tabela (MB) |\n"
	          << "| --: | --: | --: | --: | --: |\n";

	std::ofstream csv(pastaDeResultados / "nw_tempo.csv");
	csv << "n,celulas,tempo_ms,ns_por_celula,memoria_mb\n";

	for (const int tamanho : {500, 1000, 2000, 4000, 8000}) {
		const ParDeRascunhos par = rascunhosComMudancas(tamanho, 10);

		const TextDiff diff = differ.diff(juntarLinhas(par.antes), juntarLinhas(par.depois));
		if (!diffRemontaAsVersoes(diff, par) || diff.count(EditKind::Changed) != 10) {
			std::cerr << "ERRO: com " << tamanho << " linhas, o diff não remonta as duas versões\n";
			return false;
		}

		const TokenAlignmentProblem problem = TokenAlignmentProblem::forLines(par.antes, par.depois);
		const double tempoMs = medianaEmMs(5, [&] { sumidouro = aligner.align(problem).cost; });

		const std::int64_t celulas = static_cast<std::int64_t>(tamanho + 1) * (tamanho + 1);
		const double nsPorCelula = tempoMs * 1e6 / static_cast<double>(celulas);
		const double memoriaMb = static_cast<double>(celulas) * static_cast<double>(sizeof(int)) / 1e6;

		std::cout << "| " << comPontos(tamanho) << " | " << comPontos(celulas) << " | " << comVirgula(tempoMs, 1)
		          << " | " << comVirgula(nsPorCelula, 2) << " | " << comVirgula(memoriaMb, 1) << " |\n";
		csv << tamanho << ',' << celulas << ',' << tempoMs << ',' << nsPorCelula << ',' << memoriaMb << '\n';
	}

	const double memoriaCom20Mil = 20001.0 * 20001.0 * static_cast<double>(sizeof(int)) / 1e9;
	std::cout << "\nCom 20.000 linhas de cada lado, a tabela precisaria de " << comVirgula(memoriaCom20Mil, 1)
	          << " GB.\n\n";
	return true;
}

void rascunhosDeVerdade(const AlignmentDiffer& differ) {
	std::cout << "## Rascunhos de exemplos/\n\n"
	          << "O diff completo (linhas e palavras) entre dois rascunhos, mediana de 1.001 rodadas.\n\n"
	          << "| Rascunhos | Linhas antes | Linhas depois | Tempo (µs) |\n"
	          << "| -- | --: | --: | --: |\n";

	std::ofstream csv(pastaDeResultados / "rascunhos.csv");
	csv << "par,linhas_antes,linhas_depois,tempo_us\n";

	const std::vector<std::pair<std::string, std::string>> pares = {
		{"rascunho-1.txt", "rascunho-2.txt"},
		{"rascunho-2.txt", "rascunho-3.txt"},
		{"rascunho-1.txt", "rascunho-3.txt"},
	};

	for (const auto& [nomeAntes, nomeDepois] : pares) {
		const std::optional<std::string> antes = lerArquivo(pastaDeExemplos / nomeAntes);
		const std::optional<std::string> depois = lerArquivo(pastaDeExemplos / nomeDepois);
		if (!antes.has_value() || !depois.has_value()) {
			std::cout << "| " << nomeAntes << " × " << nomeDepois << " | arquivo não encontrado | | |\n";
			continue;
		}

		const TextDiff diff = differ.diff(*antes, *depois);
		const auto linhasAntes = std::count_if(diff.lines.begin(), diff.lines.end(),
		                                       [](const LineEdit& linha) { return linha.kind != EditKind::Added; });
		const auto linhasDepois = std::count_if(diff.lines.begin(), diff.lines.end(),
		                                        [](const LineEdit& linha) { return linha.kind != EditKind::Removed; });

		const double tempoUs = 1000.0 * medianaEmMs(1001, [&] {
			sumidouro = static_cast<int>(differ.diff(*antes, *depois).lines.size());
		});

		std::cout << "| `" << nomeAntes << "` × `" << nomeDepois << "` | " << linhasAntes << " | " << linhasDepois
		          << " | " << comVirgula(tempoUs, 1) << " |\n";
		csv << nomeAntes << " x " << nomeDepois << ',' << linhasAntes << ',' << linhasDepois << ',' << tempoUs << '\n';
	}
	std::cout << '\n';
}

}  // namespace

int main(int argumentos, char* valores[]) {
	// Com "--rapido", a força bruta para em n = 9: serve para conferir que o benchmark roda.
	const bool rapido = argumentos > 1 && std::string(valores[1]) == "--rapido";

	if (!std::filesystem::exists(pastaDeExemplos)) {
		std::cerr << "Rode o benchmark a partir da pasta do projeto: a pasta exemplos/ não foi encontrada aqui.\n";
		return 1;
	}
	std::filesystem::create_directories(pastaDeResultados);

	const NeedlemanWunschAligner aligner;
	const AlignmentDiffer differ(aligner);

	std::cout << "# Benchmark do diff\n\n";
	if (!forcaBrutaContraTabela(aligner, rapido ? 9 : 12)) {
		return 1;
	}
	if (!tempoDoNeedlemanWunsch(aligner, differ)) {
		return 1;
	}
	rascunhosDeVerdade(differ);

	std::cout << "Dados gravados em " << pastaDeResultados.string() << "/. Para os gráficos: python3 bench/graficos.py\n";
	return 0;
}
