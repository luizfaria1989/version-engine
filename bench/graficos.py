import csv
import pathlib

import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.ticker import FuncFormatter, MaxNLocator

RESULTADOS = pathlib.Path("bench/resultados")
GRAFICOS = pathlib.Path("docs/graficos")

TABELA = "#257de0"
FORCA_BRUTA = "#f47230"
TEXTO = "#191919"
TEXTO_SECUNDARIO = "#666666"
GRADE = "#e6e6e6"
FUNDO = "#ffffff"

plt.rcParams.update({
    "figure.facecolor": FUNDO,
    "axes.facecolor": FUNDO,
    "axes.edgecolor": GRADE,
    "axes.labelcolor": TEXTO_SECUNDARIO,
    "axes.titlecolor": TEXTO,
    "axes.titlesize": 13,
    "axes.titleweight": "bold",
    "axes.labelsize": 10,
    "axes.grid": True,
    "axes.spines.top": False,
    "axes.spines.right": False,
    "grid.color": GRADE,
    "grid.linewidth": 0.8,
    "xtick.color": TEXTO_SECUNDARIO,
    "ytick.color": TEXTO_SECUNDARIO,
    "legend.frameon": False,
    "legend.labelcolor": TEXTO,
    "font.size": 10,
    "lines.linewidth": 2,
})


def numero(valor, casas=0):
    texto = f"{valor:,.{casas}f}"
    return texto.replace(",", "_").replace(".", ",").replace("_", ".")


def eixo_brasileiro(eixo, casas=0):
    eixo.set_major_formatter(FuncFormatter(lambda valor, _: numero(valor, casas)))


def ler(nome):
    with open(RESULTADOS / nome, newline="", encoding="utf-8") as arquivo:
        return list(csv.DictReader(arquivo))


def salvar(figura, nome):
    figura.tight_layout()
    figura.savefig(GRAFICOS / nome, dpi=150)
    plt.close(figura)
    print(f"  {GRAFICOS / nome}")


def tempo_do_needleman_wunsch(linhas):
    tamanhos = [int(linha["n"]) for linha in linhas]
    tempos = [float(linha["tempo_ms"]) for linha in linhas]

    # A curva c · n² que melhor passa pelos pontos (mínimos quadrados com um parâmetro só).
    c = sum(t * n * n for n, t in zip(tamanhos, tempos)) / sum(n ** 4 for n in tamanhos)
    curva_x = list(range(0, max(tamanhos) + 1, max(tamanhos) // 200))
    curva_y = [c * n * n for n in curva_x]

    figura, eixo = plt.subplots(figsize=(7, 4.2))
    eixo.plot(curva_x, curva_y, color=TEXTO_SECUNDARIO, linewidth=1.5, linestyle="--",
              label="c · n² ajustada aos pontos")
    eixo.plot(tamanhos, tempos, "o", color=TABELA, markersize=7, label="medido")
    eixo.set_title("Tempo do Needleman–Wunsch", loc="left")
    eixo.set_xlabel("Linhas de cada rascunho (m = n)")
    eixo.set_ylabel("Tempo (ms)")
    eixo.set_xlim(left=0)
    eixo.set_ylim(bottom=0)
    eixo_brasileiro(eixo.xaxis)
    eixo_brasileiro(eixo.yaxis)
    eixo.legend(loc="upper left")
    salvar(figura, "nw-tempo.png")


def tempo_por_celula(linhas):
    tamanhos = [int(linha["n"]) for linha in linhas]
    por_celula = [float(linha["ns_por_celula"]) for linha in linhas]

    figura, eixo = plt.subplots(figsize=(7, 4.2))
    eixo.plot(tamanhos, por_celula, "-o", color=TABELA, markersize=7)
    for n, valor in zip(tamanhos, por_celula):
        eixo.annotate(numero(valor, 1), (n, valor), textcoords="offset points", xytext=(0, 9),
                      ha="center", color=TEXTO, fontsize=9)
    eixo.set_title("Tempo por célula da tabela", loc="left")
    eixo.set_xlabel("Linhas de cada rascunho (m = n)")
    eixo.set_ylabel("Nanossegundos por célula")
    eixo.set_xlim(left=0)
    eixo.set_ylim(0, max(por_celula) * 1.5)
    eixo.yaxis.set_major_locator(MaxNLocator(integer=True))
    eixo_brasileiro(eixo.xaxis)
    eixo_brasileiro(eixo.yaxis)
    salvar(figura, "nw-tempo-por-celula.png")


def memoria_da_tabela(linhas):
    tamanhos = [int(linha["n"]) for linha in linhas]
    medidos = [(n + 1) ** 2 * 4 / 1e9 for n in tamanhos]

    curva_x = list(range(0, 20001, 100))
    curva_y = [(n + 1) ** 2 * 4 / 1e9 for n in curva_x]
    vinte_mil = curva_y[-1]

    figura, eixo = plt.subplots(figsize=(7, 4.2))
    eixo.plot(curva_x, curva_y, color=TABELA)
    eixo.plot(tamanhos, medidos, "o", color=TABELA, markersize=7)
    eixo.plot([20000], [vinte_mil], "o", color=TABELA, markersize=7)
    eixo.annotate(f"20.000 linhas: {numero(vinte_mil, 1)} GB", (20000, vinte_mil), textcoords="offset points",
                  xytext=(-10, 0), ha="right", va="center", color=TEXTO, fontsize=9)
    eixo.set_title("Memória da tabela", loc="left")
    eixo.set_xlabel("Linhas de cada rascunho (m = n)")
    eixo.set_ylabel("Memória (GB)")
    eixo.set_xlim(left=0)
    eixo.set_ylim(bottom=0)
    eixo_brasileiro(eixo.xaxis)
    eixo_brasileiro(eixo.yaxis, casas=1)
    salvar(figura, "nw-memoria.png")


def forca_bruta_contra_tabela(linhas):
    tamanhos = [int(linha["n"]) for linha in linhas]
    forca_bruta = [float(linha["forca_bruta_ms"]) for linha in linhas]
    tabela = [float(linha["tabela_ms"]) for linha in linhas]

    figura, (normal, logaritmica) = plt.subplots(1, 2, figsize=(10, 4.2))
    for eixo, titulo in ((normal, "Escala normal"), (logaritmica, "Escala logarítmica")):
        eixo.plot(tamanhos, forca_bruta, "-o", color=FORCA_BRUTA, markersize=6, label="força bruta")
        eixo.plot(tamanhos, tabela, "-o", color=TABELA, markersize=6, label="tabela")
        eixo.set_title(titulo, loc="left", fontsize=11)
        eixo.set_xlabel("n (elementos de cada sequência)")
        eixo.set_ylabel("Tempo (ms)")
        eixo.set_xticks(tamanhos)

    normal.set_ylim(bottom=0)
    eixo_brasileiro(normal.yaxis)
    normal.legend(loc="upper left")

    logaritmica.set_yscale("log")
    logaritmica.yaxis.set_major_formatter(FuncFormatter(
        lambda valor, _: numero(valor) if valor >= 1 else f"{valor:g}".replace(".", ",")))
    logaritmica.annotate("força bruta", (tamanhos[-1], forca_bruta[-1]), textcoords="offset points",
                         xytext=(-6, 8), ha="right", color=TEXTO, fontsize=9)
    logaritmica.annotate("tabela", (tamanhos[-1], tabela[-1]), textcoords="offset points",
                         xytext=(-6, 8), ha="right", color=TEXTO, fontsize=9)

    figura.suptitle("Força bruta contra a tabela", x=0.01, ha="left", fontsize=13, fontweight="bold", color=TEXTO)
    salvar(figura, "forca-bruta-contra-tabela.png")


def main():
    GRAFICOS.mkdir(parents=True, exist_ok=True)
    print("Gráficos gravados:")
    needleman_wunsch = ler("nw_tempo.csv")
    tempo_do_needleman_wunsch(needleman_wunsch)
    tempo_por_celula(needleman_wunsch)
    memoria_da_tabela(needleman_wunsch)
    forca_bruta_contra_tabela(ler("forca_bruta.csv"))


if __name__ == "__main__":
    main()
