import argparse
import re
import sys

from lxml import etree

BLOCOS = {"l", "p", "stage", "head", "trailer", "opener", "closer", "item"}
IGNORADOS = {"pb", "milestone", "note", "figure", "fw"}


def nome(elemento):
    return etree.QName(elemento).localname if isinstance(elemento.tag, str) else None


def texto_em_linha(elemento):
    partes = []

    def visitar(no):
        tag = nome(no)
        if tag in IGNORADOS:
            pass
        elif tag == "g":
            ref = no.get("ref", "")
            if ref in ("char:EOLhyphen", "char:EOLunhyphen"):
                pass
            elif ref == "char:V":
                partes.append("V")
            else:
                partes.append(no.text or "")
        elif tag == "gap":
            desc = no.find("{*}desc")
            partes.append(desc.text if desc is not None and desc.text else "〈…〉")
        else:
            partes.append(no.text or "")
            for filho in no:
                visitar(filho)
                partes.append(filho.tail or "")

    partes.append(elemento.text or "")
    for filho in elemento:
        visitar(filho)
        partes.append(filho.tail or "")
    texto = "".join(partes).replace("ſ", "s")
    return re.sub(r"\s+", " ", texto).strip()


def linhas_de(no, saida):
    tag = nome(no)
    if tag is None or tag in IGNORADOS:
        return
    if tag == "sp":
        falante = None
        for filho in no:
            if nome(filho) == "speaker":
                falante = texto_em_linha(filho)
                continue
            antes = len(saida)
            linhas_de(filho, saida)
            if falante and len(saida) > antes and nome(filho) != "stage":
                saida[antes] = f"{falante} {saida[antes]}"
                falante = None
        if falante:
            saida.append(falante)
        return
    if tag in BLOCOS:
        rubricas = [r for r in no if nome(r) == "stage"]
        for rubrica in rubricas:
            no.remove(rubrica)  # sem perder o tail
        texto = texto_em_linha(no)
        if texto:
            saida.append(texto)
        for rubrica in rubricas:
            texto = texto_em_linha(rubrica)
            if texto:
                saida.append(texto)
        return
    for filho in no:
        linhas_de(filho, saida)


def remover_preservando_tail(arvore):
    for rubrica in arvore.iter("{*}stage"):
        pai = rubrica.getparent()
        if nome(pai) not in BLOCOS or not rubrica.tail:
            continue
        anterior = rubrica.getprevious()
        if anterior is not None:
            anterior.tail = (anterior.tail or "") + rubrica.tail
        else:
            pai.text = (pai.text or "") + rubrica.tail
        rubrica.tail = None


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("xml")
    parser.add_argument("--peca")
    parser.add_argument("--ate")
    parser.add_argument("--cena")
    args = parser.parse_args()

    arvore = etree.parse(args.xml, etree.XMLParser(huge_tree=True))
    remover_preservando_tail(arvore)
    corpo = arvore.find(".//{*}text/{*}body")

    if args.peca:
        pecas = [d for d in corpo.iter("{*}div") if d.get("type") == "play"]
        escolhida = [d for d in pecas if d.find("{*}head") is not None
                     and args.peca.lower() in texto_em_linha(d.find("{*}head")).lower()]
        if len(escolhida) != 1:
            sys.exit(f"esperava 1 peça com '{args.peca}', achei {len(escolhida)}")
        raiz = escolhida[0]
    else:
        raiz = corpo

    saida = []
    if args.cena:
        ato, cena = args.cena.split(".")
        linhas_de(raiz.find("{*}head"), saida)
        div_ato = raiz.find(f"{{*}}div[@type='act'][@n='{ato}']")
        linhas_de(div_ato.find("{*}head"), saida)
        linhas_de(div_ato.find(f"{{*}}div[@type='scene'][@n='{cena}']"), saida)
    else:
        linhas_de(raiz, saida)

    if args.ate:
        for i, linha in enumerate(saida):
            if linha.startswith(args.ate):
                saida = saida[:i]
                break
        else:
            sys.exit(f"não achei a rubrica '{args.ate}'")

    sys.stdout.write("\n".join(saida) + "\n")


if __name__ == "__main__":
    main()
