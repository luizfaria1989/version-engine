# Version Engine: versionador de arquivos

Diff de texto por linha e por palavra construído sobre o **alinhamento de Needleman–Wunsch**, com **programação dinâmica**.

[![Build](https://img.shields.io/github/actions/workflow/status/luizfaria1989/version-engine/ci.yml?branch=main&style=for-the-badge&logo=githubactions&logoColor=white&label=build)](https://github.com/luizfaria1989/version-engine/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![CMake](https://img.shields.io/badge/CMake-064F8C?style=for-the-badge&logo=cmake&logoColor=white)
![GoogleTest](https://img.shields.io/badge/GoogleTest-4285F4?style=for-the-badge&logo=google&logoColor=white)
![GoogleMock](https://img.shields.io/badge/GoogleMock-34A853?style=for-the-badge&logo=google&logoColor=white)
![Python (gráficos)](https://img.shields.io/badge/Python_%28gr%C3%A1ficos%29-3776AB?style=for-the-badge&logo=python&logoColor=white)
[![Apresentação](https://img.shields.io/badge/Apresenta%C3%A7%C3%A3o-FF0000?style=for-the-badge&logo=youtube&logoColor=white)](https://youtu.be/KjX7iqbzbxY)

## Destaques

- **Mais de 1 milhão de vezes mais rápido que a força bruta:** com 12 elementos de cada lado, a recursão faz 705 milhões de chamadas e leva 2,5 s; a tabela resolve em 1,8 µs.
- **Θ(mn) medido:** o tempo por célula fica entre 5,9 e 6,6 ns enquanto a tabela cresce 255 vezes.
- **Um alinhador, dois problemas:** trocando só os custos, o mesmo Needleman–Wunsch calcula a maior subsequência comum entre linhas e a distância de edição entre palavras.
- **Caso real:** o diff da peça inteira de *Othello*, entre duas edições do século XVII, sai em 0,07 s.
- **Desenvolvido com TDD**, com GoogleTest e GoogleMock, e testes rodados no CI em Linux e macOS e com AddressSanitizer e UBSan.

## Sobre

O programa compara duas versões de um arquivo de texto e mostra o que mudou, no estilo do `git diff --word-diff`: primeiro por linha (mantidas, apagadas e adicionadas) e, dentro das linhas trocadas, por palavra. No terminal, a saída é colorida como a do git.

O centro do trabalho é o alinhamento de sequências de **Needleman–Wunsch**, resolvido por programação dinâmica em Θ(mn). O mesmo alinhador resolve os dois níveis do diff, e só os custos mudam:

- nas linhas, o alinhamento de custo mínimo é a maior subsequência comum (LCS), como no `diff` do Unix;
- nas palavras, é a distância de edição de Levenshtein, contada em palavras.

Nos experimentos, a tabela resolve com 12 elementos de cada lado em 1,8 µs o que a recursão de força bruta leva 2,5 s e 705 milhões de chamadas para resolver, e o tempo por célula fica constante em torno de 6 ns enquanto a tabela cresce 255 vezes. Como caso real, o programa compara duas edições do século XVII de *Rei Lear* e *Othello*: o diff da peça inteira de *Othello* sai em 0,07 s.

## Instalação

**Linguagem**: C++17 <br>
**Compilador**: Clang ou GCC<br>
**Build**: CMake 3.20 ou superior<br>
**Testes**: GoogleTest 1.15.2, com o GoogleMock, baixado automaticamente pelo CMake na primeira configuração<br>
**Dados**: nenhum arquivo externo

No terminal, dentro da pasta do projeto:

```bash
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release
```

## Uso

Na pasta do projeto, depois de compilar:

```bash
./build-release/version
```

Aberto num terminal, o programa mostra `Version Engine: digite ajuda para ver os comandos.` e lê um comando por linha:

| Comando | O que faz |
| -- | -- |
| `comparar <a> <b>` | Mostra o que mudou do arquivo `a` para o arquivo `b`: por linha e, nas linhas trocadas, por palavra |
| `ajuda` | Lista os comandos |
| `sair` | Encerra o programa. O fim da entrada (Ctrl+D) também encerra |

Os caminhos são relativos à pasta onde o programa roda. Um caminho com espaço vai entre aspas, como em `comparar "meu rascunho.txt" outro.txt`. Com menos ou mais de dois caminhos, o programa mostra o uso (`Uso: comparar <a> <b>`); um arquivo que não existe ou uma pasta no lugar de um arquivo geram um aviso, e o programa continua. A pasta `exemplos/` tem três rascunhos de uma letra para experimentar:

```text
comparar exemplos/rascunho-1.txt exemplos/rascunho-2.txt
```

Ela também tem duas peças de Shakespeare, cada uma em duas edições do século XVII; ver [Exemplos de Shakespeare](#exemplos-de-shakespeare).

Na saída, cada linha começa com um sinal:

| Sinal | Linha |
| -- | -- |
| dois espaços | igual nas duas versões |
| `-` | apagada |
| `+` | adicionada |
| `~` | trocada; dentro dela, `[-antes-]{+depois+}` marca as palavras que mudaram, como no `git diff --word-diff` |

Num terminal, o diff também sai colorido, como o do git: vermelho no que foi apagado, verde no que foi adicionado e amarelo no sinal das linhas trocadas. Os sinais continuam lá, para a saída fazer sentido sem cor. Quando a entrada vem de um `printf` ou de um arquivo, o programa não mostra as boas-vindas; quando a saída vai para um arquivo ou para o `less`, ele não usa cores. Por isso os exemplos deste README aparecem sem cor.

## Algoritmos e modelagem

### Do texto às linhas e às palavras

O diff trabalha em dois níveis. Primeiro, os dois textos são quebrados em linhas (`TextSplitter::lines`), e o alinhamento das linhas decide quais se mantêm, quais foram apagadas e quais foram adicionadas. Depois, cada linha apagada que tem uma parecida entre as adicionadas é quebrada em palavras (`TextSplitter::words`), e um segundo alinhamento, agora das palavras, mostra o que mudou dentro dela.

- **Linhas:** separadas pela quebra de linha. Um `\r\n` do Windows vale como `\n`, e uma quebra no fim do texto não cria uma linha vazia.
- **Palavras:** separadas por espaços. A pontuação fica grudada na palavra, então `windows` e `windows,` são palavras diferentes.

Os dois níveis usam o mesmo algoritmo, o alinhamento de sequências de Needleman–Wunsch. Só os custos mudam.

### O problema: alinhamento de sequências

Dadas duas sequências X = x₁ … xₘ e Y = y₁ … yₙ, um alinhamento é um conjunto de pares (i, j) sem cruzamentos: se (i, j) e (i′, j′) estão no alinhamento e i < i′, então j < j′. Cada elemento fica num par só ou fica sem par. O custo do alinhamento soma:

- **α(xᵢ, yⱼ)** para cada par, que é zero quando os dois elementos são iguais;
- **δ** para cada elemento que ficou sem par (uma lacuna).

O objetivo é o alinhamento de custo mínimo. No código, o problema é a interface `IAlignmentProblem`, que informa os tamanhos (`lengthX`, `lengthY`) e os custos (`pairCost`, `unmatchedXCost`, `unmatchedYCost`). O alinhador (`NeedlemanWunschAligner`) não sabe se está alinhando linhas, palavras ou letras: os testes usam um problema de letras (`tests/StringProblem.hpp`).

### Subestrutura ótima e a recorrência

Seja OPT(i, j) o custo mínimo de alinhar os prefixos x₁ … xᵢ e y₁ … yⱼ. Num alinhamento ótimo desses prefixos, os últimos elementos, xᵢ e yⱼ, só podem estar em uma de três situações, porque os pares não se cruzam:

1. **xᵢ e yⱼ formam um par.** Sobra alinhar x₁ … xᵢ₋₁ com y₁ … yⱼ₋₁.
2. **xᵢ fica sem par.** Sobra alinhar x₁ … xᵢ₋₁ com y₁ … yⱼ.
3. **yⱼ fica sem par.** Sobra alinhar x₁ … xᵢ com y₁ … yⱼ₋₁.

Em cada caso, o que sobra também tem que estar alinhado da melhor forma possível (é a subestrutura ótima), então:

```text
OPT(i, j) = min( α(xᵢ, yⱼ) + OPT(i−1, j−1),
                 δ + OPT(i−1, j),
                 δ + OPT(i, j−1) )

OPT(i, 0) = i·δ        OPT(0, j) = j·δ
```

Os casos base são os prefixos vazios: alinhar i elementos contra nada custa uma lacuna para cada um.

A recursão direta resolve o mesmo subproblema muitas vezes, porque cada chamada abre outras três. Por isso ela é exponencial: com 12 elementos de cada lado, faz 705 milhões de chamadas (ver [experimentos](#força-bruta-contra-a-tabela)). Só existem (m + 1)(n + 1) subproblemas diferentes, então a programação dinâmica guarda cada resposta numa tabela e calcula cada uma uma vez só.

### A tabela, de baixo para cima

A tabela M (`CostTable`) tem (m + 1)(n + 1) células, e a célula M[i][j] guarda OPT(i, j). O `fillTable` preenche primeiro a linha e a coluna zero (os casos base) e depois as outras células, linha por linha. Cada célula usa três vizinhas que já estão prontas: a da diagonal, a de cima e a da esquerda. Os três candidatos de cada célula são calculados pela classe `CandidateCosts`, a mesma que o caminho de volta usa.

A tabela é indexada pelo tamanho do prefixo, e os elementos, pelo índice a partir de 0. Por isso a célula M[i][j] usa o custo do par `pairCost(i − 1, j − 1)`: o xᵢ dos slides é o elemento de índice i − 1 no código.

Por exemplo, `abc` contra `adc`, com α = δ = 1:

```text
        ""  a  d  c
   ""    0  1  2  3
    a    1  0  1  2
    b    2  1  1  2
    c    3  2  2  1
```

O custo ótimo é o canto de baixo, M[3][3] = 1: trocar o `b` pelo `d`.

**Complexidade:** Θ(mn) de tempo, porque cada célula custa O(1), e Θ(mn) de memória para a tabela. Os [experimentos](#tempo-do-needlemanwunsch) medem as duas: o tempo por célula fica constante, e a memória chega a 1,6 GB com 20.000 linhas de cada lado.

### O caminho de volta e o desempate

A tabela dá só o custo. Para recuperar o alinhamento, o `traceback` parte de (m, n) e volta até (0, 0). Em cada célula, ele pergunta qual dos três casos produziu o valor dela e anda para a célula correspondente, anotando uma coluna do alinhamento: um par, xᵢ sem par ou yⱼ sem par. As colunas saem de trás para frente e são invertidas no fim. O caminho tem no máximo m + n passos.

No exemplo acima, o caminho sai de M[3][3] pela diagonal três vezes, porque M[3][3] = M[2][2] + α(c, c), M[2][2] = M[1][1] + α(b, d) e M[1][1] = M[0][0] + α(a, a). O alinhamento é `a`–`a`, `b`–`d` e `c`–`c`.

Quando dois casos empatam, existe mais de um alinhamento ótimo, e a regra de desempate decide qual sai: primeiro a diagonal, depois xᵢ sem par, depois yⱼ sem par. A regra está documentada no código e tem um teste próprio (`EmpatePrefereADiagonal`): com α = 2 e δ = 1, parear `a` com `b` custa 2, o mesmo que deixar os dois sem par, e sai o par.

### Os custos: linhas e palavras

O `TokenAlignmentProblem` transforma duas listas de textos num problema de alinhamento. Entre linhas e palavras, só mudam os custos:

| Nível | α (iguais) | α (diferentes) | δ | O que o alinhamento vira |
| -- | --: | --: | --: | -- |
| Linhas (`forLines`) | 0 | 3 | 1 | A maior subsequência comum, como no `diff` do Unix |
| Palavras (`forWords`) | 0 | 1 | 1 | A distância de edição |

**Linhas: α > 2δ.** Parear duas linhas diferentes custa 3, e deixar as duas sem par custa 1 + 1 = 2. Então o alinhamento ótimo nunca pareia linhas diferentes: só linhas iguais viram pares. Minimizar o custo vira maximizar o número de pares de linhas iguais, que é a maior subsequência comum (LCS), a mesma ideia do `diff` de Hunt e McIlroy. O custo final é m + n − 2·LCS, exatamente o número de linhas apagadas mais o de adicionadas. Os oráculos conferem essa conta em 500 pares de textos sorteados.

**Palavras: α = δ = 1.** Trocar uma palavra custa 1, menos que apagar e inserir (2). É a distância de edição de Levenshtein, contada em palavras. Por isso `one` → `two` aparece como uma palavra trocada, `[-one-]{+two+}`, e não como uma apagada e outra adicionada.

### Das colunas ao diff

O `DiffAssembler` transforma as colunas do alinhamento das linhas no `TextDiff`, em duas fases:

1. **Cada coluna vira uma linha do diff.** Com os dois índices, a linha se manteve (`Kept`). Só com o índice de X, foi apagada (`Removed`). Só com o de Y, foi adicionada (`Added`).
2. **As linhas apagadas e adicionadas entre duas mantidas formam um bloco.** Dentro do bloco, a primeira apagada é pareada com a primeira adicionada, a segunda com a segunda, e assim por diante. Para cada par, as palavras das duas linhas são alinhadas com os custos de palavra. O par vira uma linha trocada (`Changed`), com as palavras marcadas, se pelo menos metade das palavras se manteve (2 · mantidas ≥ o maior número de palavras entre as duas linhas) e se alguma palavra mudou. Senão, continua como uma apagada e uma adicionada.

Na linha `I count the windows, one by one` → `I count the windows, two by two`, 5 das 7 palavras se mantêm (2 · 5 = 10 ≥ 7), e a linha vira trocada, com `[-one-]{+two+}` duas vezes.

Esse pareamento por ordem não é programação dinâmica: é a parte mais simples do diff, e é a origem da [limitação do pareamento](#limitações). O alinhamento das palavras de cada par custa Θ(pq), com p e q palavras, pequeno perto do alinhamento das linhas.

### Arquitetura: portas e adaptadores

O núcleo (`nucleo` e `alinhamento`) só conhece interfaces. O `alinhamento` não sabe nada de texto: recebe um problema com tamanhos e custos e devolve o alinhamento de custo mínimo. Quem traduz linhas e palavras em custos é o `TokenAlignmentProblem`, do `nucleo`.

| Interface | Papel | Implementação |
| -- | -- | -- |
| `IDiffer` | Compara dois textos e devolve o `TextDiff`, por linha e por palavra | `AlignmentDiffer`, usada pela `TerminalUI`; `PatienceDiffer` (não implementada) |
| `IAligner` | Alinha duas sequências com o menor custo | `NeedlemanWunschAligner`; `HirschbergAligner` (não implementada) |
| `IAlignmentProblem` | Informa ao alinhador os tamanhos das sequências e o custo de cada coluna | `TokenAlignmentProblem`; `SubProblem` (não implementada) |
| `IVersionHistory` | Guarda e compara as versões de cada documento | `VersionHistory` (não implementada) |
| `IVersionStore` | Lugar onde as versões ficam guardadas | `FolderVersionStore` (não implementada) |
| `IClock` | Data e hora de cada versão | `SystemClock` (não implementada) |

As classes marcadas como não implementadas são os extras: existem só como esqueleto, e a lista completa dos métodos está em [Trabalhos futuros](#trabalhos-futuros).

O `main` é o único lugar que conhece as classes concretas: ele monta as peças e as entrega ao núcleo. Isso permite trocar qualquer peça sem mexer no resto. Os testes aproveitam isso com os mocks do GoogleMock (`tests/Mocks.hpp`), um para cada interface: o `DiffAssembler`, por exemplo, pode ser testado com um `MockAligner` que devolve o alinhamento que o teste mandar. O [diagrama de componentes](#diagrama-de-componentes) mostra essas ligações: o `nucleo` só conversa com os outros componentes por três portas.

## Organização do código

| Pasta ou arquivo | Responsabilidade |
| -- | -- |
| `estrutura/terminal/main.cpp` | Ponto de entrada: monta o `NeedlemanWunschAligner`, o `AlignmentDiffer` e a `TerminalUI`, e decide se há cores e boas-vindas, conforme a saída e a entrada sejam um terminal |
| `estrutura/terminal/` | `TerminalUI`: laço de comandos, leitura dos arquivos e chamada do diff; `DiffFormatter`: o diff em texto, com os sinais de cada linha e as palavras trocadas, com ou sem cores; `Colors`: o enum que liga e desliga as cores. O `printVersions` da `TerminalUI`, do histórico, não está implementado |
| `estrutura/nucleo/` | `AlignmentDiffer`, `DiffAssembler`, `TokenAlignmentProblem`, `TextSplitter`, a interface `IDiffer`, as structs `TextDiff`, `LineEdit` e `WordEdit` e o enum `EditKind`. Extras, ainda não implementados: `PatienceDiffer`, `VersionHistory`, a struct `Version` e as interfaces `IVersionHistory`, `IVersionStore` e `IClock` |
| `estrutura/alinhamento/` | `NeedlemanWunschAligner`, `CostTable`, as interfaces `IAligner` e `IAlignmentProblem` e as structs `Alignment` e `AlignmentColumn`. Extras, ainda não implementados: `HirschbergAligner`, `LinearSpaceCost`, `SubProblem`, `IndexRange` e `LongestIncreasingSubsequence` |
| `estrutura/adaptadores/` | Extras, ainda não implementados: `FolderVersionStore` (versões guardadas numa pasta) e `SystemClock` |
| `estrutura/NotImplemented.hpp` | Corpo provisório dos métodos dos extras, que ficaram como [trabalhos futuros](#trabalhos-futuros) |
| `tests/` | Suíte de testes, com um arquivo por classe, os mocks das interfaces (`Mocks.hpp`) e os oráculos |
| `bench/` | Benchmark (`bench_diff.cpp`) e gráficos (`graficos.py`); os dados medidos ficam em `bench/resultados/` |
| `exemplos/` | Rascunhos de uma letra, usados na demonstração e nos testes, e Othello e Rei Lear em duas edições antigas, com as fontes (`fontes.md`) e o script que converte as transcrições (`extrair_tcp.py`) |
| `docs/astah/` | Projeto do Astah |
| `docs/diagramas/` | Diagramas exportados do Astah |
| `docs/diagramas-antigos/` | As versões anteriores dos diagramas, guardadas como registro: as de antes da refatoração e as de antes das cores |
| `docs/graficos/` | Gráficos do benchmark |

## Diagramas UML

Os diagramas foram feitos no Astah. O projeto fica em [`docs/astah/`](docs/astah/), e as imagens exportadas, em [`docs/diagramas/`](docs/diagramas/). As versões anteriores ficam em [`docs/diagramas-antigos/`](docs/diagramas-antigos/), como registro de como o projeto mudou: em `antes-da-refatoracao/`, os seis diagramas do começo do projeto; em `antes-das-cores/`, os quatro que mudaram quando o diff ganhou cores.

### Diagrama de classes

As classes dos quatro pacotes (`terminal`, `nucleo`, `adaptadores` e `alinhamento`), com atributos, métodos e relações. As interfaces estão em cinza, as structs em verde, os enums `EditKind` e `Colors` em roxo e os utilitários (`TextSplitter`, `DiffFormatter`, `LinearSpaceCost` e `LongestIncreasingSubsequence`) em azul. O diagrama inclui as classes dos extras (o histórico de versões, o patience diff e o Hirschberg), que ainda não foram implementadas: no código, elas existem só como esqueleto. A lista está em [Trabalhos futuros](#trabalhos-futuros).

[![Diagrama de classes](docs/diagramas/classes.svg)](docs/diagramas/classes.svg)

### Diagrama de componentes

Os quatro pacotes vistos como componentes, cada um com as suas classes, nas mesmas cores do diagrama de classes, e as interfaces por onde eles se ligam. É o desenho da [arquitetura de portas e adaptadores](#arquitetura-portas-e-adaptadores):

- **Bolinha e meia-lua:** a bolinha é uma interface que o componente fornece; a meia-lua, uma interface que ele usa. Quando as duas se encaixam, um componente atende ao que o outro precisa.
- **Portas:** os quadradinhos na borda são as portas, os únicos pontos por onde um componente conversa com os outros. O `nucleo` tem três. Pela porta `diff`, ele fornece o `IDiffer` e o `IVersionHistory` ao `terminal`. Pela porta `alinhamento`, ele usa o `IAligner` e fornece o `IAlignmentProblem`: o `alinhamento` define o que precisa saber do problema, e o `nucleo` responde com o `TokenAlignmentProblem`, que traduz linhas e palavras em custos. Pela porta `historico`, ele usa o `IVersionStore` e o `IClock`, fornecidos pelos `adaptadores`.
- **«create»:** o `main`, no `terminal`, cria as classes concretas dos outros componentes e as liga. É o único lugar que conhece as classes concretas.
- **«read» e «write»:** os `adaptadores` leem e gravam as versões no artefato `versoes`, a pasta onde elas ficam guardadas.

A porta `historico`, os `adaptadores` e o `IVersionHistory` são do histórico de versões, que ainda não foi implementado (ver [Trabalhos futuros](#trabalhos-futuros)).

[![Diagrama de componentes](docs/diagramas/componentes.svg)](docs/diagramas/componentes.svg)

### Diagramas de sequência

#### SEQ1 - Inicialização

O `main` monta as peças na ordem das dependências: o `NeedlemanWunschAligner`, o `AlignmentDiffer`, que recebe o alinhador, e a `TerminalUI`, que recebe o differ, o `std::cin` e o `std::cout`. Depois, chama o `run()`, que é a SEQ3. Se alguma etapa lançar uma exceção, o `main` escreve a mensagem no `std::cerr` e devolve 1.

[![Diagrama de sequências: inicialização](docs/diagramas/seq1-inicializacao.svg)](docs/diagramas/seq1-inicializacao.svg)

#### SEQ2 - AlignmentDiffer.diff(before, after)

O caminho de um diff. O texto vira linhas, as linhas viram um problema de alinhamento com os custos de linha (`forLines`), e o Needleman–Wunsch devolve as colunas (a ATV1 e a ATV2 mostram como). O `DiffAssembler` transforma as colunas em linhas mantidas, apagadas e adicionadas e chama o `closeBlock` para cada bloco de mudanças entre duas linhas mantidas. Dentro do bloco, cada linha apagada é pareada com uma adicionada, e o `wordEdits` alinha as palavras das duas, agora com os custos de palavra (`forWords`). O par vira uma linha trocada se as duas linhas forem parecidas e tiverem alguma palavra diferente; senão, fica apagada e adicionada. O mesmo alinhador resolve os dois níveis: só o problema muda.

[![Diagrama de sequências: diff](docs/diagramas/seq2-diff.svg)](docs/diagramas/seq2-diff.svg)

#### SEQ3 - TerminalUI.run()

O laço do terminal: cada linha da entrada é um comando, até o `sair` ou o fim da entrada. O `comparar` vai para o `compare`, que confere se vieram exatamente dois caminhos, lê os dois arquivos (uma pasta conta como arquivo que não abre), pede o diff ao `IDiffer` e passa o resultado ao `DiffFormatter`, que monta o texto. A `TerminalUI` só conhece a interface: nos testes, quem responde ao `diff` é o `MockDiffer`.

[![Diagrama de sequências: terminal](docs/diagramas/seq3-terminal.svg)](docs/diagramas/seq3-terminal.svg)

### Diagramas de atividades

#### ATV1 - NeedlemanWunschAligner.fillTable(problem)

O preenchimento da [tabela](#a-tabela-de-baixo-para-cima). A primeira coluna e a primeira linha só têm lacunas: alinhar um prefixo com nada custa uma lacuna por elemento. Depois, cada célula fica com o menor dos três casos da recorrência: parear os dois últimos elementos, deixar o último de X sem par ou deixar o último de Y sem par. Como a tabela é preenchida em ordem, as três células de que cada conta depende já estão prontas. No código, cada caso é um método da classe `CandidateCosts`, que o traceback também usa; uma nota nos dois diagramas mostra a conta de cada método.

[![Diagrama de atividades: filltable](docs/diagramas/atv1-filltable.svg)](docs/diagramas/atv1-filltable.svg)

#### ATV2 - NeedlemanWunschAligner.traceback(problem, costTable)

O [caminho de volta](#o-caminho-de-volta-e-o-desempate). A partir da última célula, o laço descobre de qual caso a célula veio, comparando o valor dela com o custo de cada caso, e anda para a célula de origem até chegar em (0, 0). A ordem das decisões é a regra de desempate: primeiro a diagonal, depois o elemento de X sem par e por último o de Y, que dispensa teste. Cada passo gera uma coluna, de trás para frente, por isso o `reverse` no fim.

[![Diagrama de atividades: traceback](docs/diagramas/atv2-traceback.svg)](docs/diagramas/atv2-traceback.svg)

## Experimentos e comparação

O benchmark (`bench/bench_diff.cpp`) roda em Release. Antes de medir, ele confere que o diff remonta as duas versões e que a força bruta e a tabela chegam no mesmo custo: um benchmark de resultado errado não mede nada. Cada tempo é a mediana de várias rodadas, que ignora as rodadas atrasadas pelo sistema operacional. Na pasta do projeto:

```bash
cmake --build build-release --target version_bench
./build-release/version_bench
python3 bench/graficos.py
```

O `version_bench` imprime as tabelas abaixo e grava os dados em `bench/resultados/`; o `graficos.py` desenha os gráficos em `docs/graficos/`.

Os números abaixo foram medidos num MacBook Air com o chip Apple M2, com o Apple Clang 21 em Release (`-O3`). Em outro computador, os tempos mudam; o número de chamadas da força bruta e as proporções, não.

### Força bruta contra a tabela

A recursão de OPT(i, j) sem memória resolve o mesmo subproblema muitas vezes: cada chamada abre até três outras, e cada elemento a mais multiplica o número de chamadas por quase 6. A tabela resolve cada um dos (m + 1)(n + 1) subproblemas uma vez só. O número de chamadas não depende do computador; os tempos, sim.

Duas sequências de n letras sorteadas, com troca e lacuna custando 1:

| n | Chamadas da força bruta | Força bruta (ms) | Tabela (ms) | Vezes mais lenta |
| --: | --: | --: | --: | --: |
| 2 | 31 | 0,0003 | 0,0003 | 0,8 |
| 3 | 160 | 0,0013 | 0,0005 | 2,7 |
| 4 | 841 | 0,0063 | 0,0006 | 10 |
| 5 | 4.494 | 0,0332 | 0,0009 | 37 |
| 6 | 24.319 | 0,1749 | 0,0011 | 155 |
| 7 | 132.864 | 0,9273 | 0,0012 | 766 |
| 8 | 731.281 | 3,8735 | 0,0012 | 3.206 |
| 9 | 4.048.726 | 14,3388 | 0,0010 | 14.338 |
| 10 | 22.523.359 | 79,6698 | 0,0013 | 63.735 |
| 11 | 125.797.984 | 490,0110 | 0,0016 | 309.350 |
| 12 | 704.966.809 | 2544,6900 | 0,0018 | 1.454.108 |

[![Força bruta contra a tabela](docs/graficos/forca-bruta-contra-tabela.png)](docs/graficos/forca-bruta-contra-tabela.png)

Com 12 elementos de cada lado, a força bruta faz 705 milhões de chamadas e leva 2,5 s; a tabela resolve os mesmos 169 subproblemas em 1,8 µs, mais de um milhão de vezes mais rápido. No outro extremo, com 2 elementos, a força bruta ainda ganha: 31 chamadas custam menos que montar uma tabela de 9 células. Na escala normal, a tabela nem sai do zero. Na logarítmica, a força bruta vira quase uma reta: é o crescimento exponencial.

### Tempo do Needleman–Wunsch

O alinhamento preenche uma célula da tabela para cada par de linhas, então o tempo é Θ(mn): dobrar o número de linhas quadruplica o tempo.

Dois rascunhos de n linhas com 10 linhas editadas. O tempo é só o alinhamento das linhas (tabela e caminho de volta), mediana de 5 rodadas:

| Linhas (m = n) | Células da tabela | Tempo (ms) | ns por célula | Memória da tabela (MB) |
| --: | --: | --: | --: | --: |
| 500 | 251.001 | 1,7 | 6,64 | 1,0 |
| 1.000 | 1.002.001 | 6,4 | 6,41 | 4,0 |
| 2.000 | 4.004.001 | 23,5 | 5,87 | 16,0 |
| 4.000 | 16.008.001 | 95,8 | 5,98 | 64,0 |
| 8.000 | 64.016.001 | 392,1 | 6,13 | 256,1 |

[![Tempo do Needleman–Wunsch](docs/graficos/nw-tempo.png)](docs/graficos/nw-tempo.png)

Os pontos medidos seguem a curva c · n². A prova mais direta do Θ(mn) é a coluna de nanossegundos por célula, que fica entre 5,9 e 6,6 ns enquanto a tabela cresce 255 vezes:

[![Tempo por célula da tabela](docs/graficos/nw-tempo-por-celula.png)](docs/graficos/nw-tempo-por-celula.png)

### Memória da tabela

A tabela guarda (m + 1)(n + 1) inteiros. Com 8.000 linhas de cada lado são 256 MB; com 20.000, 1,6 GB. É o limite prático do Needleman–Wunsch, e é o problema que o algoritmo de Hirschberg (seção 6.7 do Kleinberg e Tardos) resolve: o mesmo alinhamento ótimo em espaço linear, dividindo o problema ao meio.

[![Memória da tabela](docs/graficos/nw-memoria.png)](docs/graficos/nw-memoria.png)

### Rascunhos de verdade

Para o uso real, comparar rascunhos de uma letra, o diff completo (linhas e palavras) leva microssegundos. Mediana de 1.001 rodadas:

| Rascunhos | Linhas antes | Linhas depois | Tempo (µs) |
| -- | --: | --: | --: |
| `rascunho-1.txt` × `rascunho-2.txt` | 13 | 13 | 10,1 |
| `rascunho-2.txt` × `rascunho-3.txt` | 13 | 14 | 9,4 |
| `rascunho-1.txt` × `rascunho-3.txt` | 13 | 14 | 14,7 |

## Exemplos de Shakespeare

Algumas peças de Shakespeare chegaram até nós em duas impressões diferentes: um Quarto (um livro pequeno, com uma peça só) e o First Folio de 1623, que reuniu as peças depois da morte do autor. As duas versões diferem na grafia, na pontuação, em palavras e em linhas inteiras. É um caso real do problema deste trabalho: duas versões de um mesmo texto.

| Pasta | Edições |
| -- | -- |
| `exemplos/rei-lear/` | Quarto de 1608 e First Folio de 1623 |
| `exemplos/othello/` | Quarto de 1622 e First Folio de 1623 |

Cada pasta tem a peça inteira e a primeira cena (`cena-1-1-*.txt`). Os textos são transcrições das impressões originais feitas pelo EEBO-TCP, em domínio público; a ortografia é a da época ("vs" para "us", "haue" para "have"). As fontes e as regras de conversão estão em [`exemplos/fontes.md`](exemplos/fontes.md).

### Rei Lear: o diff funcionando

O diff da primeira cena tem 484 linhas. Na pasta do projeto, o comando abaixo mostra só o trecho em que Lear deserda Cordélia:

```bash
printf 'comparar exemplos/rei-lear/cena-1-1-quarto-1608.txt exemplos/rei-lear/cena-1-1-folio-1623.txt\n' \
  | ./build-release/version | sed -n '152,175p'
```

```text
+ Lear. But goes thy heart with this?
- Cord. I good my Lord.
+ Cor. I my good Lord.
~ Lear. So [-yong-]{+young,+} and so [-vntender.-]{+vntender?+}
~ [-Cord.-]{+Cor.+} So [-yong-]{+young+} my [-Lord-]{+Lord,+} and true.
~ Lear. [-Well-] [-let-]{+Let+} it be so, thy truth then be thy [-dower,-]{+dowre:+}
  For by the sacred radience of the Sunne,
~ The [-mistresse-]{+miseries+} of [-Heccat,-]{+Heccat+} and the [-might,-]{+night:+}
~ By all the operation of the [-orbs,-]{+Orbes,+}
~ From [-whome-]{+whom+} we [-doe-]{+do+} [-exsist-]{+exist,+} and cease to [-be-]{+be,+}
~ [-Hecre-]{+Heere+} I disclaime all my [-paternall-]{+Paternall+} care,
~ [-Propinquitie-]{+Propinquity+} and property of blood,
~ And as a stranger to my heart and [-me-]{+me,+}
~ [-Hould-]{+Hold+} thee from this for [-euer,-]{+euer.+} [-the-]{+The+} barbarous [-Scythyan,-]{+Scythian,+}
~ Or he that makes his generation {+messes+}
- Messes to gorge his appetite
+ To gorge his appetite, shall to my bosome
~ [-Shall-] [-bee-]{+Be+} as well neighbour'd, [-pittyed-]{+pittied,+} and [-relieued-]{+releeu'd,+}
~ As thou my sometime [-daughter.-]{+Daughter.+}
  Kent. Good my Liege.
- Lear. Peace Kent, come not between the Dragon &his wrath,
+ Lear. Peace Kent,
+ Come not betweene the Dragon and his wrath,
  I lou'd her most, and thought to set my rest
```

O trecho mostra os quatro tipos de diferença entre as edições:

- **Grafia e pontuação:** "yong" vira "young", "Hould" vira "Hold", e as vírgulas e os dois-pontos mudam de lugar. São as linhas trocadas (`~`), com as palavras marcadas.
- **Palavras diferentes:** "The mistresse of Heccat, and the might" no Quarto é "The miseries of Heccat and the night" no Folio.
- **Abreviação de quem fala:** "Cord." no Quarto, "Cor." no Folio.
- **Quebra dos versos:** o Quarto imprime "Peace Kent, come not between the Dragon &his wrath" numa linha só, e o Folio divide em duas. O diff por linha vê uma linha apagada e duas adicionadas. O mesmo acontece com "messes", que no Folio sobe para a linha de cima.

### Rei Lear: a limitação do pareamento

Um pouco antes, nas linhas 112 a 139 do mesmo diff, está a troca de falas que só existe no Folio: "Nothing?" e "Nothing.". O Folio também reescreve em verso uma fala que o Quarto imprime como prosa, então esse bloco do Folio tem bem mais linhas que o do Quarto. Como o pareamento das linhas trocadas é feito pela ordem, cada linha apagada é comparada com a linha errada, e o diff sai alternando `-` e `+`:

```text
- Cord. Good my Lord,
+ Cor. Nothing my Lord.
- You haue begot me, bred me, loued me,
+ Lear. Nothing?
+ Cor. Nothing.
+ Lear. Nothing will come of nothing, speake againe.
```

O resultado continua correto, porque as duas versões se reconstroem a partir dele, mas fica difícil de ler. É a limitação descrita em [Limitações](#limitações), e a solução está em [Trabalhos futuros](#trabalhos-futuros): parear as linhas do bloco com o próprio Needleman–Wunsch, em vez da ordem.

### Othello e a peça inteira

No Othello, o Folio corta os palavrões da primeira cena, provavelmente por causa de uma lei inglesa de 1606 que proibia juramentos no palco: o "TVsh, neuer tell me" do Quarto vira "NEuer tell me", e o "S'blood, but you will not heare me" vira "But you'l not heare me". A cópia digitalizada desse Quarto tem muitas letras ilegíveis, marcadas com `•` (455 das 3.135 linhas), e elas aparecem no diff como palavras trocadas.

As peças inteiras também servem de teste de tamanho. O diff completo de cada uma, no mesmo MacBook Air dos experimentos (mediana de três execuções, medidas com o `/usr/bin/time -l`):

| Peça | Linhas do Quarto | Linhas do Folio | Células da tabela | Tempo (s) | Memória (MB) |
| -- | --: | --: | --: | --: | --: |
| Rei Lear | 2.463 | 2.905 | 7,2 milhões | 0,05 | 37 |
| Othello | 3.135 | 3.352 | 10,5 milhões | 0,07 | 51 |

A maior parte da memória é a tabela das linhas, com 4 bytes por célula: 29 MB no Rei Lear e 42 MB no Othello. Para ver o diff inteiro do Othello:

```bash
printf 'comparar exemplos/othello/quarto-1622.txt exemplos/othello/folio-1623.txt\n' | ./build-release/version | less -S
```

## Screenshots

O programa no terminal (iTerm, no macOS), com as cores, e os testes no CLion.

**Abrindo o programa e comparando a primeira cena do Rei Lear.** O programa mostra as boas-vindas, o `ajuda` lista os comandos e o `comparar` mostra o diff colorido. Logo no começo aparece a [limitação do pareamento](#limitações): o Folio tem duas linhas a mais (`Actus Primus.` e `Scoena Prima.`), então cada linha apagada é comparada com a linha errada, e falas quase iguais, como a primeira de Kent, saem como apagada e adicionada em vez de trocada.

[![O programa comparando a primeira cena do Rei Lear](docs/capturas/terminal-rei-lear-2.png)](docs/capturas/terminal-rei-lear-2.png)

**O trecho em que Lear deserda Cordélia.** São as mesmas linhas do [exemplo do Rei Lear](#rei-lear-o-diff-funcionando), agora com as cores: em vermelho o que só existe no Quarto, em verde o que só existe no Folio e, nas linhas trocadas (`~`), só as palavras que mudaram.

[![O diff colorido do trecho de Cordélia](docs/capturas/terminal-rei-lear-1.png)](docs/capturas/terminal-rei-lear-1.png)

**Os 103 testes passando no CLion,** com a configuração All CTest.

[![Os 103 testes passando no CLion](docs/capturas/testes-clion.png)](docs/capturas/testes-clion.png)

### Exemplo de execução

Uma sessão com os rascunhos de `exemplos/`. Depois das boas-vindas, o programa não mostra um prompt: a linha que começa com `comparar` é o comando digitado, e o resto é a resposta. No terminal a resposta sai colorida; aqui, sem cor.

**Do rascunho 1 para o 2:**

```text
$ ./build-release/version
Version Engine: digite ajuda para ver os comandos.
comparar exemplos/rascunho-1.txt exemplos/rascunho-2.txt
  the city sleeps beneath the rain
~ I count the windows, [-one-]{+two+} by [-one-]{+two+}
  and every light becomes your name
+ until the morning finds me here
  
  stay, stay until the morning
  stay, stay until the morning
  
  the trains go home without a sound
- the river keeps its secrets down
+ I hold the night like a borrowed coat
- I hold the night like borrowed time
  
  stay, stay until the morning
  stay, stay until the morning
```

O segundo verso trocou `one by one` por `two by two`, e as palavras aparecem marcadas na linha trocada (`~`). Depois do terceiro verso entrou um verso novo (`+`). No segundo bloco, um verso foi apagado e outro reescrito, mas o reescrito não virou uma linha trocada: é a [limitação do pareamento pela ordem](#limitações), porque a linha apagada antes dele ficou com o par.

**Do rascunho 2 para o 3:**

```text
comparar exemplos/rascunho-2.txt exemplos/rascunho-3.txt
  the city sleeps beneath the rain
  I count the windows, two by two
  and every light becomes your name
  until the morning finds me here
  
  stay, stay until the morning
  stay, stay until the morning
  
~ the [-trains-]{+last+} [-go-]{+train+} [-home-]{+leaves+} without a sound
  I hold the night like a borrowed coat
+ and wear it till the colors fade
  
  stay, stay until the morning
~ {+don't+} [-stay,-]{+go,+} [-stay-]{+not+} until the morning
```

Aqui aparecem os três tipos de mudança dentro de uma linha: palavras trocadas (`[-trains-]{+last+}`), uma palavra adicionada no começo (`{+don't+}`) e as que se mantêm sem marca.

**Avisos:**

```text
comparar exemplos/rascunho-1.txt
Uso: comparar <a> <b>
comparar exemplos/rascunho-1.txt exemplos/nao-existe.txt
Não foi possível abrir o arquivo: "exemplos/nao-existe.txt"
comparar exemplos/rascunho-1.txt exemplos/rascunho-1.txt
Os arquivos são iguais.
sair
```

Com um caminho só, o programa mostra o uso. Com um arquivo que não existe, ele avisa e continua esperando comandos. Um arquivo comparado com ele mesmo dá o aviso de arquivos iguais. O `sair` encerra.

### Diagramas

Os diagramas UML (classes, componentes, sequência e atividades) estão na seção [Diagramas UML](#diagramas-uml).

## Validação

```bash
cmake --build build-release
ctest --test-dir build-release --output-on-failure
```

O projeto foi desenvolvido com TDD: cada teste foi escrito antes do código que ele testa, com o GoogleTest, e cada ciclo (teste vermelho, código verde, refatoração) virou um commit. Cada classe tem o seu arquivo de teste em `tests/`. Para testar uma classe sem depender das outras, os testes usam os mocks do GoogleMock em `tests/Mocks.hpp`, um para cada interface: a `TerminalUI`, por exemplo, é testada com um `MockDiffer` que devolve o diff que o teste mandar, sem passar pelo alinhamento.

```text
100% tests passed, 0 tests failed out of 103
```

| Classe ou camada | Arquivo | Testes | O que cobre |
| -- | -- | --: | -- |
| Esqueleto | `test_esqueleto.cpp` | 4 | As classes se montam como no `main`, e um mock devolve o que o teste manda |
| `AlignmentColumn` e `TextDiff` | `test_structs.cpp` | 8 | O `==` das colunas (uma lacuna é diferente do índice 0), o `count` de cada tipo de linha e o `isIdentical`, inclusive com o diff vazio |
| `CostTable` | `test_cost_table.cpp` | 2 | Cada célula guarda o próprio valor, e o `at` de leitura devolve o que foi gravado |
| `NeedlemanWunschAligner` | `test_needleman_wunsch.cpp` | 11 | O exemplo dos slides (`ocurrance` × `occurrence` custa 2), `kitten` × `sitting` custa 3, as bordas vazias, α > 2δ nunca pareia, as colunas do caminho de volta e a regra de desempate (no empate, a diagonal) |
| `TextSplitter` | `test_text_splitter.cpp` | 9 | Linhas (`\r\n`, quebra no fim, linha em branco no meio) e palavras (espaços repetidos, pontuação grudada na palavra) |
| `TokenAlignmentProblem` | `test_token_problem.cpp` | 5 | Tamanhos e custos: 3 para trocar uma linha, 1 para trocar uma palavra e 1 para cada lacuna |
| `DiffAssembler` | `test_diff_assembler.cpp` | 12 | As colunas viram linhas mantidas, apagadas e adicionadas; linhas parecidas viram trocadas, com as palavras; o pareamento nunca atravessa uma linha mantida; uma linha que só muda espaços fica apagada e adicionada |
| `AlignmentDiffer` | `test_alignment_differ.cpp` | 4 | Textos iguais, um dos lados vazio e uma linha que muda de lugar |
| `DiffFormatter` | `test_diff_formatter.cpp` | 10 | O texto do diff: os sinais de cada linha, as palavras trocadas, apagadas e adicionadas e o aviso de arquivos iguais, comparando a saída inteira; com cor, a apagada em vermelho, a adicionada em verde, o `~` em amarelo, e a mantida e o aviso sem cor |
| `TerminalUI` | `test_terminal_ui.cpp` | 13 | Os comandos, com a entrada e a saída injetadas: ajuda, sair, linha vazia, comando desconhecido, o `comparar` com menos ou mais de dois caminhos, arquivo que não abre, pasta no lugar de arquivo e a ligação com o `DiffFormatter`, com e sem cor |
| Oráculos do alinhamento | `test_oraculos.cpp` | 10 | 8 testes do próprio gabarito e o NW contra a força bruta em 1.000 problemas sorteados |
| Oráculos do diff | `test_oraculos.cpp` | 9 | 7 testes do próprio gabarito e o `AlignmentDiffer` em 1.000 pares de textos sorteados |
| Dados reais | `test_dados_reais.cpp` | 6 | Os três rascunhos de `exemplos/` e um arquivo de 2.000 linhas com 10 mudanças |
| **Total** | | **103** | |

### Oráculos

Os testes com exemplos fixos só conferem os casos que alguém pensou em escrever. Os oráculos conferem o resultado contra um gabarito independente, em centenas de casos sorteados com semente fixa (o mesmo sorteio em toda execução, então uma falha sempre se repete):

- **Alinhamento** (`tests/AlignmentOracle.hpp`): a recursão de OPT(i, j) sem memória, exponencial, calcula o custo ótimo em problemas de até 6 elementos de cada lado, e o NW tem que chegar no mesmo número. As colunas também são conferidas: cada índice aparece uma vez, em ordem e sem cruzamentos, e a soma dos custos das colunas tem que ser igual ao custo devolvido. Metade dos problemas usa um custo sorteado para cada par e cada lacuna, o que pega erros que os exemplos com um α e um δ só deixam passar, como trocar o custo da lacuna de X pelo de Y.
- **Diff** (`tests/DiffOracle.hpp`): juntando as linhas de cada lado do diff, as duas versões têm que sair exatamente iguais aos textos originais, com os índices em sequência. E o diff tem que ser o mínimo: o número de linhas apagadas e adicionadas é m + n − 2 · LCS, com a maior subsequência comum calculada por força bruta.

Cada gabarito tem os seus próprios testes, que conferem que ele recusa os resultados errados: um gabarito que aceita qualquer coisa não pega erro nenhum.

### Sanitizers

A suíte inteira também roda com o AddressSanitizer e o UndefinedBehaviorSanitizer, que acusam leitura fora da memória e comportamento indefinido, sem nenhum erro:

```bash
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer"
cmake --build build-debug
ctest --test-dir build-debug --output-on-failure
```

### Teste manual

O arquivo `tests/roteiro_terminal.txt` tem uma sessão completa do terminal, um comando por linha. Na pasta do projeto:

```bash
./build-release/version < tests/roteiro_terminal.txt
```

| Comando do roteiro | Resultado esperado |
| -- | -- |
| `ajuda` | A lista dos comandos |
| `comparar exemplos/rascunho-1.txt exemplos/rascunho-2.txt` | O diff, com `one by one` → `two by two` numa linha trocada |
| `comparar exemplos/rascunho-2.txt exemplos/rascunho-3.txt` | O diff, com duas linhas trocadas e uma adicionada |
| `comparar exemplos/rascunho-1.txt exemplos/nao-existe.txt` | Aviso de que o arquivo não abriu, e o programa continua |
| linha vazia | Nada |
| `xyz` | Aviso de comando desconhecido, e o programa continua |
| `sair` | Encerra |
| `ajuda` | Não roda: o programa já encerrou |

## Outros

### Limitações

- **Linha que muda de lugar:** aparece como apagada num ponto e adicionada no outro. O alinhamento não detecta movimento, porque as colunas nunca se cruzam.
- **Pareamento pela ordem:** dentro de um bloco de mudanças, a primeira linha apagada é pareada com a primeira adicionada, e assim por diante. Se a linha parecida não está na mesma posição, o par não vira uma linha trocada. Do rascunho 1 para o 2, `I hold the night like borrowed time` → `I hold the night like a borrowed coat` aparece como apagada e adicionada, porque a linha apagada antes dela (`the river keeps its secrets down`) ficou com o par. Num texto com muitas linhas a mais de um lado, o efeito é maior: veja [o exemplo do Rei Lear](#rei-lear-a-limitação-do-pareamento).
- **Memória:** a tabela do Needleman–Wunsch ocupa Θ(mn), cerca de 1,6 GB com 20.000 linhas de cada lado.
- **Comparação exata:** maiúsculas, espaços e pontuação contam como mudança; `windows` e `windows,` são palavras diferentes. Uma linha que só muda espaços aparece como apagada e adicionada, porque o diff por palavra não tem nenhuma palavra para marcar.
- **Arquivos inteiros:** os dois arquivos são lidos inteiros para a memória antes da comparação.

### Trabalhos futuros

O diagrama de classes foi desenhado com o projeto completo, e o código dos extras existe como esqueleto: os métodos compilam, mas lançam a exceção do `estrutura/NotImplemented.hpp`. Esses arquivos ficam no repositório como o desenho do que vem depois:

- **Pareamento pelo alinhador:** alinhar o bloco de linhas apagadas e adicionadas com o próprio Needleman–Wunsch, em vez de parear pela ordem, resolve a limitação do pareamento descrita acima. É uma segunda programação dinâmica dentro da primeira.
- **Versão com memória:** a recursão de OPT(i, j) de cima para baixo, guardando os resultados, para fechar a sequência força bruta → memória → tabela.
- **Patience diff:** as linhas que aparecem uma vez só nas duas versões viram âncoras, escolhidas pela maior subsequência crescente (`LongestIncreasingSubsequence`), e o alinhamento só roda nos trechos entre elas. É a ideia do `git diff --patience`.
- **Histórico de versões:** `VersionHistory`, com as versões guardadas numa pasta (`FolderVersionStore`) e a data do `SystemClock`, e os comandos do terminal para salvar, listar e restaurar versões.
- **Merge de três vias:** juntar duas edições da mesma versão base, marcando os conflitos.
- **Hirschberg:** o mesmo alinhamento ótimo em espaço linear (`HirschbergAligner`, `LinearSpaceCost`, `SubProblem` e `IndexRange`), que resolve o limite de memória da tabela.

Os métodos que ainda não foram implementados. Quase todos existem como esqueleto e lançam a exceção do `NotImplemented.hpp` com o próprio nome; os do `Main` estão só no diagrama:

| Classe | Pacote | Métodos não implementados | Extra |
| -- | -- | -- | -- |
| `PatienceDiffer` | `nucleo` | `diff`, `anchors` | Patience diff |
| `LongestIncreasingSubsequence` | `alinhamento` | `of`, `lengthQuadratic` | Patience diff |
| `VersionHistory` | `nucleo` | `save`, `versions`, `diff`, `changesSinceLatest`, `restore`, `documents`, `find` | Histórico de versões |
| `FolderVersionStore` | `adaptadores` | `append`, `versions`, `documents` | Histórico de versões |
| `SystemClock` | `adaptadores` | `now` | Histórico de versões |
| `TerminalUI` | `terminal` | `printVersions` (o resto da classe está implementado) | Histórico de versões |
| `Main` | `terminal` | `makeAligner` e `makeDiffer`, e os argumentos `argc` e `argv` do `main`: hoje o `main()` não lê argumentos e sempre monta o Needleman–Wunsch com o `AlignmentDiffer` | Escolher o alinhador e o differ (Hirschberg, patience diff) |
| `HirschbergAligner` | `alinhamento` | `align`, `alignRange`, `splitPoint` | Hirschberg |
| `LinearSpaceCost` | `alinhamento` | `forward`, `backward`, `optimalCost` | Hirschberg |
| `SubProblem` | `alinhamento` | `wholeProblem`, `rangeX`, `rangeY`, `lengthX`, `lengthY`, `pairCost`, `unmatchedXCost`, `unmatchedYCost` | Hirschberg |
| `IndexRange` | `alinhamento` | `length`, `middle` | Hirschberg |

As interfaces dos extras (`IVersionHistory`, `IVersionStore` e `IClock`) e a struct `Version` já estão completas, mas o programa ainda não as usa: só o esqueleto dos extras e os mocks dos testes (`tests/Mocks.hpp`). O pareamento pelo alinhador, a versão com memória e o merge de três vias não têm esqueleto: estão só no plano.

## Contexto acadêmico

Trabalho individual da disciplina **Projeto de Algoritmos** (FCTE/UnB, 2026.2), no conteúdo de **Programação Dinâmica** (lista 58). O desenvolvimento aconteceu no repositório [`projeto-de-algoritmos-2026/G58_Programacao_Dinamica_PA_26.2`](https://github.com/projeto-de-algoritmos-2026/G58_Programacao_Dinamica_PA_26.2), da organização da disciplina; este repositório guarda uma cópia com o histórico completo de commits.

**Autor**: Luiz Guilherme Morais da Costa Faria<br>
**Apresentação em vídeo**: [https://youtu.be/KjX7iqbzbxY](https://youtu.be/KjX7iqbzbxY)

## Licença

O código deste projeto está sob a [licença MIT](LICENSE). Os arquivos de terceiros incluídos no repositório seguem as próprias licenças, indicadas neste README.
