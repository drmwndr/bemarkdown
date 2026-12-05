# Translating BeMarkDown

*[Português (Brasil)](#português-brasil) abaixo.*

BeMarkDown uses Haiku's standard translation system. Each language is one
plain text file in the `locales/` folder, named after the language code:

| File | Language |
| --- | --- |
| `en.catkeys` | English (the original strings) |
| `es.catkeys` | Spanish |
| `fr.catkeys` | French |
| `it.catkeys` | Italian |
| `ja.catkeys` | Japanese |
| `pt_BR.catkeys` | Portuguese (Brazil) |

## The file format

The first line is a header. Leave it as it is, except for the language name.

Every other line is one piece of text, with four columns separated by a
**tab** character:

    original text <TAB> context <TAB> comment <TAB> translation

Only change the **last column**. For example, in `pt_BR.catkeys`:

    Save as…	MainWindow		Salvar como…

Tips:

- Use a text editor that keeps tabs as tabs (StyledEdit and Pe do).
- Keep placeholders like `%name%` exactly as they are; the program replaces
  them with a file name.
- Keep `\"` as it is: it stands for a quotation mark.
- Keep the `…` and `&` characters where the original has them.
- Save the file as UTF-8.

## Improving an existing translation

1. Open `locales/<code>.catkeys` and edit the last column of the lines you
   want to change.
2. Build and run the program (see the README) to check the result.
3. Open a pull request, or attach the file to an issue.

## Adding a new language

1. Copy `locales/en.catkeys` to `locales/<code>.catkeys`, using Haiku's
   language code (for example `de` for German, `it` for Italian, `pt` for
   Portuguese from Portugal).
2. On the first line, replace `English` with the name of your language.
3. Translate the last column of every other line.
4. Add the code to the `LOCALES` line of the `Makefile`.
5. Add the language to the `kLanguages` list in `src/Constants.h`, written
   in its own language (for example `{ "de", "Deutsch" },`), so it shows up
   in **File > Preferences…**.
6. Open a pull request. If steps 4 and 5 feel too technical, just send the
   `.catkeys` file in an issue and a developer will do them.

## For developers: when strings change

Every text shown to the user must go through `B_TRANSLATE()`. After adding or
changing one, regenerate the English file:

    make catkeys

Then add the new lines to the other `.catkeys` files (untranslated lines can
keep the English text in the last column until someone translates them).

---

## Português (Brasil)

O BeMarkDown usa o sistema de tradução padrão do Haiku. Cada idioma é um
arquivo de texto simples na pasta `locales/`, com o código do idioma no nome
(`pt_BR.catkeys`, `es.catkeys`, `fr.catkeys`, `it.catkeys`, `ja.catkeys`; `en.catkeys` tem os textos
originais em inglês).

Cada linha, depois da primeira, tem quatro colunas separadas por **tab**:

    texto original <TAB> contexto <TAB> comentário <TAB> tradução

Altere apenas a **última coluna**. Mantenha `%name%`, `\"` e `…` como estão e
salve o arquivo em UTF-8.

**Para corrigir uma tradução:** edite a última coluna em
`locales/<código>.catkeys`, compile e teste, e abra um pull request (ou anexe o
arquivo em uma issue).

**Para adicionar um idioma:** copie `locales/en.catkeys` para
`locales/<código>.catkeys`, troque `English` na primeira linha pelo nome do
idioma, traduza a última coluna, acrescente o código na linha `LOCALES` do
`Makefile` e o idioma na lista `kLanguages` em `src/Constants.h`. Se esses
dois últimos passos parecerem técnicos demais, mande só o arquivo `.catkeys` em
uma issue que alguém do projeto faz o resto.
