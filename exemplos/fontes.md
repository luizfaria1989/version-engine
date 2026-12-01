# Fontes dos exemplos

## Rascunhos

`rascunho-1.txt`, `rascunho-2.txt` e `rascunho-3.txt` são uma letra original escrita para este projeto, em três versões. São os exemplos usados pelos testes (`DadosReaisTest`).

## Shakespeare: Quarto contra First Folio

Duas peças de Shakespeare chegaram até nós em duas impressões diferentes, com poucos anos entre elas: um Quarto (livro pequeno, de uma peça só) e o First Folio de 1623 (as obras reunidas). As duas versões diferem em palavras, em linhas inteiras, na ortografia e na pontuação. Isso faz delas um caso real de "duas versões de um mesmo texto", que é exatamente o que o diff compara.

| Arquivo | Impressão | STC | EEBO-TCP | Linhas |
|---|---|---|---|---|
| `othello/quarto-1622.txt` | *The Tragœdy of Othello, the Moore of Venice*, Quarto 1 (1622) | 22305 | [A11992](https://github.com/textcreationpartnership/A11992) | 3.135 |
| `othello/folio-1623.txt` | *The Tragedie of Othello, the Moore of Venice*, First Folio (1623) | 22273 | [A11954](https://github.com/textcreationpartnership/A11954) | 3.352 |
| `rei-lear/quarto-1608.txt` | *M. William Shak-speare: his true chronicle historie of the life and death of King Lear*, Quarto 1 (1608) | 22292 | [A11978](https://github.com/textcreationpartnership/A11978) | 2.463 |
| `rei-lear/folio-1623.txt` | *The Tragedie of King Lear*, First Folio (1623) | 22273 | [A11954](https://github.com/textcreationpartnership/A11954) | 2.905 |

Os arquivos `cena-1-1-*.txt` de cada pasta trazem só a primeira cena (ato 1, cena 1). Eles servem para demonstração e têm entre 183 e 307 linhas.

### Licença

As peças são de domínio público. As transcrições vêm da fase 1 do EEBO-TCP (Text Creation Partnership), que foi liberada em domínio público ([CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/)) em 1º de janeiro de 2015. O TCP transcreve a impressão como ela é: a ortografia, a pontuação e as maiúsculas são as da época. Por isso, edições modernas (como as da Folger), que têm direitos sobre o trabalho de edição, não foram usadas.

### Conversão

O script `extrair_tcp.py` converte o XML (TEI) do TCP em texto puro. Ele só mexe em convenções tipográficas; as palavras de cada impressão ficam como estão.

- Cada verso, parágrafo de prosa, rubrica e título vira uma linha.
- O nome de quem fala vai no começo da primeira linha da fala, como na impressão (por exemplo, `Iag. S'blood, but you will not heare me,`).
- O "ſ" (s longo) vira "s". O Quarto de Othello já vinha assim do TCP, e o Folio não; sem isso, quase toda palavra com "s" sairia como trocada.
- O hífen de fim de linha some e a palavra se junta.
- Itálico, letra capitular, quebras de página e espaços repetidos não entram.

Os símbolos abaixo são do próprio TCP e continuam no texto:

| Símbolo | Significado |
|---|---|
| `•` | letra ilegível na cópia digitalizada (um por letra) |
| `〈◊〉` | palavra ilegível |
| `〈…〉` | trecho ilegível de tamanho incerto |
| `▪` | sinal de pontuação não identificado |
| `̄` (sobre a vogal) | abreviação de "m" ou "n" da época, como em "thē" para "them" |

### O que esperar do diff

- **Linhas inteiras novas ou cortadas.** O Folio de Othello tem cerca de 160 linhas que não estão no Quarto, como a canção do salgueiro (*Willough*) no ato 4. O Folio também termina com a lista de personagens, que o Quarto não tem.
- **Palavrões cortados.** O Folio tira juramentos como "Tush" e "S'blood" da primeira cena de Othello.
- **Atos e cenas.** Os Quartos não dividem a peça em atos e cenas, e o Folio divide (`Actus Primus.`, `Scoena Prima.`). Essas linhas aparecem como adicionadas.
- **Ortografia e pontuação.** "Citty" vira "Cittie", "Gloster" vira "Gloucester", "vs," vira "vs:". Como a comparação é exata, a maioria das linhas sai como trocada ou como apagada e adicionada, e poucas saem iguais.
- **Quebra dos versos.** Às vezes o mesmo verso foi dividido em linhas de jeito diferente nas duas edições. O diff por linha vê isso como linhas diferentes.
- **Cópia ruim do Quarto de Othello.** O TCP transcreveu esse Quarto de um microfilme ruim: 455 das 3.135 linhas (36 das 183 da primeira cena) têm alguma letra ilegível (`•`). As duas versões do Rei Lear estão quase limpas.

### Como gerar de novo

O script precisa do `lxml` (`pip install lxml`). Na raiz do projeto:

```bash
mkdir -p /tmp/tcp && for id in A11992 A11978 A11954; do
  git clone --depth 1 https://github.com/textcreationpartnership/$id.git /tmp/tcp/$id
done

X=exemplos/extrair_tcp.py
python3 $X /tmp/tcp/A11992/A11992.xml > exemplos/othello/quarto-1622.txt
python3 $X /tmp/tcp/A11954/A11954.xml --peca "Othello" > exemplos/othello/folio-1623.txt
python3 $X /tmp/tcp/A11992/A11992.xml --ate "Enter Othello, Iago, and attendants" > exemplos/othello/cena-1-1-quarto-1622.txt
python3 $X /tmp/tcp/A11954/A11954.xml --peca "Othello" --cena 1.1 > exemplos/othello/cena-1-1-folio-1623.txt
python3 $X /tmp/tcp/A11978/A11978.xml > exemplos/rei-lear/quarto-1608.txt
python3 $X /tmp/tcp/A11954/A11954.xml --peca "KING LEAR" > exemplos/rei-lear/folio-1623.txt
python3 $X /tmp/tcp/A11978/A11978.xml --ate "Enter Bastard Solus." > exemplos/rei-lear/cena-1-1-quarto-1608.txt
python3 $X /tmp/tcp/A11954/A11954.xml --peca "KING LEAR" --cena 1.1 > exemplos/rei-lear/cena-1-1-folio-1623.txt
```

Os Quartos não marcam cenas, então a primeira cena deles é cortada antes da rubrica que abre a segunda (`--ate`). No Folio, ela é escolhida pela divisão de cenas (`--cena 1.1`).
