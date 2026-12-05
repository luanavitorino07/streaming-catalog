# Catálogo de Streaming

Projeto desenvolvido em linguagem C para gerenciamento e consulta de um catálogo de filmes, utilizando diferentes algoritmos de ordenação, busca e estruturas de dados. O sistema utiliza uma base de dados de filmes inspirada no conjunto IMDb Top 1000 e disponibiliza uma interface gráfica para interação com o catálogo.

## Funcionalidades

- Importação de filmes a partir de arquivos CSV.
- Cadastro, consulta, edição e remoção de filmes.
- Identificação única de cada filme por meio de um ID.
- Busca de filmes por ID e título.
- Ordenação do catálogo por diferentes critérios.
- Interface gráfica desenvolvida com GTK 3.
- Comparação do desempenho de diferentes algoritmos de ordenação e busca.
- Coleta de métricas de desempenho, como comparações e movimentações.

## Estruturas de dados e algoritmos

### Ordenação

Foram implementados os seguintes algoritmos:

- **Insertion Sort:** algoritmo elementar de ordenação.
- **Quick Sort:** versão com pivô inicial.
- **Quick Sort:** versão com pivô aleatório.
- **Heap Sort:** algoritmo baseado em heap binário.

A ordenação pode ser realizada pelos seguintes critérios:

- Nota (rating).
- Ano de lançamento.
- Número de votos.
- Título.
- ID.

### Busca

Foram implementados diferentes métodos de busca:

- **Busca sequencial:** percorre os elementos até encontrar o registro desejado.
- **Busca binária:** realiza buscas em uma coleção previamente ordenada.
- **Busca por interpolação:** utiliza a distribuição dos valores para estimar a posição do elemento.
- **Busca por título:** permite localizar filmes pelo título.

### Tabela Hash

Foi implementada uma tabela hash com tratamento de colisões por encadeamento separado (*Separate Chaining*).

A estrutura permite inserção, busca e remoção de registros, além da análise do fator de carga e de métricas relacionadas às colisões e operações de busca.

## Tecnologias utilizadas

- Linguagem C.
- GCC.
- GTK 3.
- Python.
- Jupyter Notebook.
- Bibliotecas padrão da linguagem C.

## Organização do projeto

```text
streaming-catalog/
│
├── data/
│   └── imdb_clean.csv
│
├── src/
│   ├── main.c
│   ├── gui.c
│   ├── Catalog.c
│   ├── CSV.c
│   ├── Sort.c
│   └── Search.c
│
├── tad/
│   ├── Movie.h
│   ├── Catalog.h
│   ├── Sort.h
│   ├── Search.h
│   └── Hash.h
│
├── tests/
│
├── experiments/
│
├── notebooks/
│
├── results/
│
├── run.sh
└── README.md
```

## Instalação e execução

### Pré-requisitos

É necessário ter o GCC, o GTK 3 e o `pkg-config` instalados.

Em distribuições baseadas em Ubuntu ou Debian, as dependências podem ser instaladas com:

```bash
sudo apt update
sudo apt install build-essential libgtk-3-dev pkg-config
```

### Compilação

Na raiz do projeto, execute:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 \
    $(pkg-config --cflags gtk+-3.0) \
    -Itad \
    src/main.c src/gui.c \
    src/Catalog.c src/CSV.c src/Sort.c src/Search.c \
    -o streaming_catalog \
    $(pkg-config --libs gtk+-3.0)
```

### Execução

Após a compilação, execute:

```bash
./run.sh
```

Por padrão, o programa carrega `data/imdb_clean.csv`.

Também é possível informar outro arquivo CSV:

```bash
./run.sh caminho/para/arquivo.csv
```

**Observação:** o script `run.sh` remove temporariamente algumas variáveis de ambiente relacionadas ao carregamento de bibliotecas. Isso evita conflitos de bibliotecas em determinadas configurações do ambiente Snap do VS Code.

## Testes

O projeto possui testes para verificar o funcionamento dos módulos e das operações implementadas.

Os testes contemplam aspectos como:

- Inserção, consulta, atualização e remoção de registros.
- Importação de dados a partir de arquivos CSV.
- Comportamento dos algoritmos de ordenação e busca.
- Funcionamento da tabela hash.
- Tratamento de situações inválidas e casos extremos.

## Experimentos e análise de desempenho

Foram realizados experimentos para comparar o desempenho dos algoritmos implementados.

As análises consideram diferentes tamanhos de entrada e condições dos dados, utilizando métricas como:

- Número de comparações.
- Número de movimentações.
- Tempo de execução.
- Número de colisões e operações na tabela hash.

Os resultados são organizados em arquivos CSV e analisados por meio de notebooks Jupyter, que apresentam tabelas, gráficos e discussões sobre o comportamento dos algoritmos.

## Objetivo acadêmico

Este projeto foi desenvolvido como atividade acadêmica para a disciplina de Introdução à Ciência de Computação II do ICMC USP, com o objetivo de aplicar conceitos de estruturas de dados e análise de algoritmos, explorando diferentes estratégias de organização, ordenação e busca de informações em uma coleção de registros.

## Autores:
Emerson Camilo Pizarro Laquise 		Nº USP 17983986
Luana Assunção Vitorino			Nº USP 17906825
Pedro de Freitas Sena			Nº USP 17864854
