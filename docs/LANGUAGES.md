# Code highlighting languages

*[Português (Brasil)](#português-brasil) below.*

BeMarkDown colors the code inside fenced code blocks:

    ```python
    def hello():
        print("Hello, Haiku!")
    ```

The word after the backticks (`python`) picks the language. Each language is
a small text file in the `languages/` folder, so anyone can add or improve
one without writing C++.

## Where the files are read from

1. `languages/` next to the application (or in the source folder, when
   running from `objects.*/`).
2. `/boot/system/data/BeMarkDown/languages` and
   `/boot/system/non-packaged/data/BeMarkDown/languages`.
3. `~/config/data/BeMarkDown/languages`,
   `~/config/non-packaged/data/BeMarkDown/languages` and
   `~/config/settings/BeMarkDown/languages`.

Files read later win: a file of yours with the alias `python` replaces the
built-in Python. Restart BeMarkDown after changing a file.

## The format

One `key = value` per line. Lines starting with `#` are comments. A key can
be repeated to continue a long list.

| Key | Meaning | Example |
|-----|---------|---------|
| `name` | Name of the language | `name = Python` |
| `aliases` | Words after ```` ``` ```` that select it (required) | `aliases = python py` |
| `keywords` | Reserved words | `keywords = if else while` |
| `types` | Types and built-in names | `types = int str` |
| `constants` | Constant words | `constants = True False None` |
| `line_comment` | Starts a comment up to the end of the line (several allowed) | `line_comment = // #` |
| `block_comment` | Start and end of a block comment | `block_comment = /* */` |
| `strings` | Characters that open and close a string | `strings = " '` |
| `long_strings` | Strings opened and closed by the same text, across lines | `long_strings = """` |
| `multiline_strings` | `yes` when ordinary strings can span lines | `multiline_strings = yes` |
| `variables` | Characters that start a variable: `$HOME`, `${x}`, `$(VAR)`, `@name` | `variables = $` |
| `preprocessor` | Text that, at the start of a line, colors the whole line | `preprocessor = #` |
| `function_calls` | `yes` to color a word followed by `(` | `function_calls = yes` |
| `word_chars` | Extra characters allowed inside words | `word_chars = - ?` |
| `case_insensitive` | `yes` when case does not matter | `case_insensitive = yes` |
| `markup_tags` | `yes` to color `<tag>` names (HTML, XML) | `markup_tags = yes` |

Numbers are colored in every language. Look at the files in `languages/`
for complete examples, and send yours as a pull request.

---

# Português (Brasil)

O BeMarkDown colore o código dentro dos blocos de código cercados:

    ```python
    def ola():
        print("Olá, Haiku!")
    ```

A palavra depois das crases (`python`) escolhe a linguagem. Cada linguagem é
um pequeno arquivo de texto na pasta `languages/`, então qualquer pessoa pode
adicionar ou melhorar uma sem escrever C++.

## De onde os arquivos são lidos

1. `languages/` ao lado do aplicativo (ou na pasta do código-fonte, quando
   executado a partir de `objects.*/`).
2. `/boot/system/data/BeMarkDown/languages` e
   `/boot/system/non-packaged/data/BeMarkDown/languages`.
3. `~/config/data/BeMarkDown/languages`,
   `~/config/non-packaged/data/BeMarkDown/languages` e
   `~/config/settings/BeMarkDown/languages`.

Os arquivos lidos por último valem: um arquivo seu com o apelido `python`
substitui o Python embutido. Reinicie o BeMarkDown depois de alterar um
arquivo.

## O formato

Um `chave = valor` por linha. Linhas começando com `#` são comentários. Uma
chave pode se repetir para continuar uma lista longa. As chaves são as da
tabela acima: `name` (nome), `aliases` (palavras depois de ```` ``` ````,
obrigatório), `keywords` (palavras reservadas), `types` (tipos e nomes
embutidos), `constants` (constantes), `line_comment` (comentário até o fim
da linha), `block_comment` (início e fim de comentário de bloco), `strings`
(caracteres que abrem e fecham strings), `long_strings` (strings abertas e
fechadas pelo mesmo texto, em várias linhas), `multiline_strings` (`yes`
quando strings comuns podem ocupar várias linhas), `variables` (caracteres
que iniciam variáveis: `$HOME`, `${x}`, `$(VAR)`, `@nome`), `preprocessor`
(texto que, no início da linha, colore a linha inteira), `function_calls`
(`yes` para colorir palavra seguida de `(`), `word_chars` (caracteres extras
dentro de palavras), `case_insensitive` (`yes` quando maiúsculas não
importam) e `markup_tags` (`yes` para colorir nomes de `<tag>`).

Números são coloridos em todas as linguagens. Veja os arquivos em
`languages/` para exemplos completos e envie o seu como pull request.
