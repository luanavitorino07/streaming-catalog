# Catálogo de Streaming (Antigo Projeto da Locadora)

Projeto desenvolvido em linguagem C para gerenciamento e consulta de um catálogo de filmes, utilizando diferentes algoritmos de ordenação, busca e estruturas de dados.

O sistema utiliza uma base de dados inspirada no IMDb Top 1000 e disponibiliza uma interface gráfica desenvolvida com GTK 3. Também são utilizados Python e Jupyter Notebook para a realização e análise dos experimentos de desempenho.

## Funcionalidades

- Importação de filmes a partir de arquivos CSV.
- Cadastro, consulta, edição e remoção de filmes.
- Identificação única de cada filme por meio de um ID.
- Busca de filmes por ID e título.
- Ordenação do catálogo por diferentes critérios.
- Interface gráfica para interação com o catálogo.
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
- MSYS2 (Windows).
- Python 3.
- Jupyter Notebook.
- NumPy.
- Pandas.
- Matplotlib.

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
├── experiments/
├── notebooks/
├── results/
│
├── requirements.txt
├── run.sh
└── README.md
```

## Instalação e execução

### Linux

#### Pré-requisitos

É necessário ter o GCC, GTK 3 e `pkg-config` instalados.

Em distribuições baseadas em Ubuntu ou Debian:

```bash
sudo apt update
sudo apt install build-essential libgtk-3-dev pkg-config
```

#### Compilação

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

#### Execução

Após a compilação:

```bash
./run.sh
```

Por padrão, o programa carrega `data/imdb_clean.csv`.

Também é possível informar outro arquivo CSV:

```bash
./run.sh caminho/para/arquivo.csv
```

**Observação:** o script `run.sh` remove temporariamente algumas variáveis de ambiente relacionadas ao carregamento de bibliotecas. Isso evita conflitos em determinadas configurações do ambiente Snap do VS Code.

### Windows

Para compilar e executar o projeto no Windows, é necessário utilizar o MSYS2 com o ambiente UCRT64.

#### 1. Instalação do MSYS2

Baixe e instale o MSYS2 pelo site oficial:

https://www.msys2.org/

#### 2. Instalação das dependências

Abra o terminal **MSYS2 UCRT64** e execute:

```bash
pacman -Syu
```

Caso seja solicitado, feche e reabra o terminal UCRT64. Em seguida, instale:

```bash
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-gtk3 mingw-w64-ucrt-x86_64-pkgconf
```

#### 3. Acessar a pasta do projeto

Acesse a pasta em que o repositório foi baixado. Por exemplo:

```bash
cd /c/Users/Usuario/streaming-catalog
```

#### 4. Compilação

Na raiz do projeto, execute:

```bash
gcc -std=c11 -Wall -Wextra -Wpedantic -O2 \
    $(pkg-config --cflags gtk+-3.0) \
    -Itad \
    src/main.c src/gui.c \
    src/Catalog.c src/CSV.c src/Sort.c src/Search.c \
    -o streaming_catalog.exe \
    $(pkg-config --libs gtk+-3.0)
```

#### 5. Execução

```bash
./streaming_catalog.exe data/imdb_clean.csv
```

**Observação:** o script `run.sh` é destinado ao Linux. No Windows, a compilação e a execução devem ser realizadas diretamente pelo terminal MSYS2 UCRT64.

## Python e Jupyter Notebook

Os notebooks são utilizados para executar e analisar os experimentos de desempenho, organizar os resultados e gerar gráficos comparativos.

### Pré-requisitos

É necessário ter Python 3 e pip instalados.

As bibliotecas utilizadas são:

- **NumPy:** operações numéricas.
- **Pandas:** manipulação e análise de dados.
- **Matplotlib:** geração de gráficos.
- **Jupyter:** execução dos notebooks.

### Instalação das dependências

Na raiz do projeto, execute:

```bash
python -m venv .venv
```

Para ativar o ambiente virtual no Linux:

```bash
source .venv/bin/activate
```

No Windows (PowerShell):

```powershell
.venv\Scripts\Activate.ps1
```

No Windows (MSYS2 UCRT64):

```bash
source .venv/Scripts/activate
```

Com o ambiente virtual ativado, instale as dependências:

```bash
python -m pip install --upgrade pip
pip install -r requirements.txt
```

### Arquivo requirements.txt

O arquivo `requirements.txt` deve conter:

```text
numpy
pandas
matplotlib
jupyter
ipykernel
```

### Executando os notebooks

Com as dependências instaladas e o ambiente virtual ativado, execute:

```bash
jupyter notebook
```

O Jupyter abrirá no navegador. Acesse a pasta `notebooks/` e selecione o notebook desejado.

**Observação:** os arquivos CSV utilizados pelos notebooks devem permanecer nos caminhos indicados no próprio código ou na organização do projeto.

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

Este projeto foi desenvolvido para a disciplina de Introdução à Ciência de Computação II do ICMC USP, com o objetivo de aplicar conceitos de estruturas de dados e análise de algoritmos, explorando diferentes estratégias de organização, ordenação e busca de informações em uma coleção de registros.

## Autores:
Emerson Camilo Pizarro Laquise  Nº USP 17983986

Luana Assunção Vitorino			Nº USP 17906825

Pedro de Freitas Sena			Nº USP 17864854
