# Consultoria Trombaferro

**Sistema de consultas por poder, conectividade entre regiões e atendimento por prioridade, desenvolvido em C++11.**

Projeto acadêmico de Estruturas de Dados do curso de Ciência da Computação da Universidade Federal de Minas Gerais (UFMG), desenvolvido em 2026.

Continuação temática da [Forja de Blibblon](https://github.com/LucasSiqueiraCampoDallOrto/forja-de-blibblon). Na consultoria, os clientes chegam com suas builds prontas. O programa calcula o poder de cada cliente, mantém um índice dos clientes ativos, organiza a fila de atendimento e consulta a conectividade do mapa.

## Funcionalidades

- Cadastro de atributos e clientes com builds fixas; atributos repetidos no cadastro ficam com o último valor informado.
- Cálculo do poder como a soma dos valores da build, incluindo valores negativos.
- Busca por poder exato e por intervalo de poderes.
- Migração entre índice AVL (`A`) e tabela hash (`H`), preservando os clientes ativos.
- Encerramento de clientes e remoção do índice.
- Atendimento por maior prioridade, com desempate pelo menor identificador do cliente.
- Cadastro de regiões e rotas de mão dupla, com custos positivos.
- Consulta de conectividade entre regiões.

## Estruturas implementadas

| Estrutura | Uso |
|---|---|
| Árvore AVL | Índice ordenado por poder e ID, com balanceamento na inserção e remoção |
| Tabela hash | Índice por poder, com colisões tratadas por listas encadeadas |
| Heap binário | Fila de prioridade armazenada em vetor dinâmico próprio |
| Listas de adjacência | Armazenamento das rotas de cada região |
| Conjuntos disjuntos | Conectividade com união por tamanho e compressão de caminhos |
| Vetor dinâmico próprio | Cadastros, builds, heap e estruturas auxiliares |
| Merge sort | Ordenação auxiliar estável, implementada no projeto |

O programa principal não utiliza contêineres prontos da biblioteca padrão nem `std::sort`. O uso de `std::string` e dos fluxos de entrada e saída foi permitido no trabalho.

A classe `SistemaConsultoria` integra os módulos. A `main` lê a entrada por linha e encaminha cada comando ao sistema. O índice armazena pares de poder e identificador; os dados completos permanecem no cadastro de clientes. Atender com `Z` retira uma ocorrência da fila, enquanto `D` encerra o cliente e o remove do índice. Prioridade e poder são valores independentes.

## Organização

| Caminho | Conteúdo |
|---|---|
| `src/` | Implementações em C++ e ponto de entrada |
| `include/` | Cabeçalhos dos TADs e implementações dos templates |
| `examples/` | Entrada do exemplo do enunciado e saída esperada |
| `experiments/` | Bancada experimental, verificação da instrumentação e scripts Python |
| `experiments/resultados_meu_pc/` | CSVs, gráficos e registros das medições no PC do autor |
| `docs/relatorio-tecnico.pdf` | Documentação, complexidade e análise experimental |
| `Makefile` | Compilação do programa |

As pastas `bin/` e `obj/` são criadas pelo Makefile. Executáveis, objetos e arquivos temporários não são versionados.

## Compilação e execução

Requisitos do programa: `g++` com suporte a C++11 e `make`. No Windows com MinGW, utilize `mingw32-make`.

### Linux e macOS

Na raiz do repositório:

```bash
make all
./bin/tp2.out < examples/exemplo_entrada.txt
```

### Windows com MinGW e PowerShell

```powershell
mingw32-make all
cmd /c ".\bin\tp2.out < examples\exemplo_entrada.txt"
```

Para digitar sua própria entrada no Windows:

```powershell
cmd /c .\bin\tp2.out
```

Digite um comando por linha e pressione Enter após o último comando. Para encerrar a entrada no terminal do Windows, utilize Ctrl+Z e Enter; em terminais Unix, Ctrl+D.

A saída do exemplo está em [examples/exemplo_saida.txt](examples/exemplo_saida.txt). O exemplo foi conferido por comparação exata da saída do executável. 

Para limpar a compilação, execute `make clean` ou `mingw32-make clean`.

## Comandos

| Comando | Função |
|---|---|
| `E A` / `E H` | Seleciona ou migra o índice |
| `A nome` | Cadastra um atributo |
| `C nome k id_atributo valor ...` | Cadastra um cliente com `k` pares de atributo e valor |
| `D id_cliente` | Encerra o cliente e o remove do índice |
| `BP poder` | Lista clientes ativos com aquele poder, em ordem de ID |
| `BF minimo maximo` | Lista clientes ativos no intervalo fechado, em ordem de poder e ID |
| `R nome` | Cadastra uma região |
| `T regiao1 regiao2 custo` | Cadastra uma rota nos dois sentidos |
| `CC regiao1 regiao2` | Informa se as regiões estão conectadas |
| `F id_cliente prioridade` | Acrescenta uma ocorrência à fila |
| `Z k` | Atende até `k` ocorrências por prioridade |

Os identificadores começam em zero para cada tipo de entidade. Um cliente pode aparecer mais de uma vez na fila. As builds permanecem fixas após o cadastro.

## Análise experimental

A bancada compara AVL e hash em inserções, remoções, buscas pontuais, faixas e migrações. Também investiga a rotatividade dos clientes, a distribuição dos poderes e perfis com predominância de atualizações ou consultas. Para conectividade, compara conjuntos disjuntos com busca em largura (BFS), variando regiões e rotas.

As medições incluídas foram realizadas no PC do autor: Intel Core i9-12900K, aproximadamente 31,7 GiB de RAM, Windows 11 e GCC/MinGW 6.3.0. Foram realizadas cinco repetições de tempos e uma coleta separada de contadores.

Para a remoção no ensaio do índice com 8.192 clientes:

| Distribuição de poderes | AVL: mediana por operação (µs) | Hash: mediana por operação (µs) |
|---|---:|---:|
| Poderes distintos (`n8192_d0`) | 0,208 | 0,030 |
| Um único poder (`n8192_d1`) | 0,209 | 10,405 |

Com poderes distintos, o hash apresentou remoções mais rápidas nessa configuração. Quando todos os clientes têm o mesmo poder, eles se concentram no mesmo balde, aumentando o percurso da lista. A AVL continua organizada pelo par poder e ID e mantém o balanceamento.

![Comparação das operações do índice](experiments/resultados_meu_pc/01_indice.png)

Os demais gráficos, os dados brutos e o resumo estão em [resultados_meu_pc](experiments/resultados_meu_pc/). O [relatório técnico](docs/relatorio-tecnico.pdf) apresenta as configurações, a análise de complexidade e a discussão de memória e localidade.

Os tempos pertencem ao ambiente e às cargas registrados. As estimativas de memória consideram as estruturas da implementação, e não o consumo total do processo. A análise de cache é qualitativa.

## Repetir os experimentos

São necessários Python 3 e `g++`. Matplotlib é opcional para gerar novos gráficos; os gráficos existentes já podem ser consultados sem instalar a biblioteca.

A partir da raiz:

```bash
python experiments/preparar.py
python experiments/medir.py tempos 5 resultados_novos
python experiments/medir.py contadores 1 resultados_novos
python experiments/resumir.py resultados_novos
```

A preparação compila os módulos e verifica a instrumentação. As coletas de tempos e de contadores devem ser executadas separadamente. Novos resultados são guardados em `experiments/resultados_novos/`, preservando a coleta original.

## Versão do código e exercícios

O código inclui métodos auxiliares acrescentados durante a preparação para a entrevista, como contagens na build, consultas aos extremos da AVL, contagens na hash e no heap, operações sobre vizinhos e tamanhos dos componentes.

Os resultados experimentais incluídos são da coleta anterior a esses acréscimos. Os hashes nos registros identificam os arquivos usados naquela coleta; as medições não foram refeitas para esta organização do repositório. 

## Autor e documentação

Lucas Siqueira Campo Dall Orto — Ciência da Computação, UFMG.

- [Relatório técnico em PDF](docs/relatorio-tecnico.pdf)
- [TP1: Forja de Blibblon](https://github.com/LucasSiqueiraCampoDallOrto/forja-de-blibblon)


