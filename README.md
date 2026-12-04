# BeMarkDown

A native Markdown editor for [Haiku](https://www.haiku-os.org), inspired by the
design guidelines of BeOS.

*[Português (Brasil)](#português-brasil) abaixo.*

## Status

Version 1.0. See the [release notes](docs/RELEASE-NOTES.md). BeMarkDown has:

- one window per document, with File and Edit menus and BeOS-style shortcuts
- opens files from Tracker, the command line or the Open panel
- saves files as `text/markdown`
- warns before closing a window with unsaved changes
- formatting toolbar and Format menu: headings, bold, italic, strikethrough,
  code, bulleted and numbered lists, quotes, links and horizontal rules
  (each one toggles on and off and can be undone), plus a Table… command
  that inserts an empty table of the chosen size
- choice of display font in the View menu: monospaced, serif or sans serif
- optional formatting while you edit (View > Show formatting): headings,
  emphasis, code, links, lists and quotes are shown with fonts and colors;
  the Markdown symbols can be hidden (View > Hide Markdown symbols) and
  reappear only on the line being edited
- split view (View > Show preview): the plain text on the left and the
  rendered Markdown on the right, updated as you type and scrolled along
  with the editor; rendering uses [md4c](https://github.com/mity/md4c)
  (GitHub flavored Markdown: tables, task lists, strikethrough, autolinks)
- syntax highlighting of code blocks (```` ```python ````), in the editor and
  in the preview: C/C++, Python, shell, JavaScript/TypeScript, JSON, YAML, SQL,
  HTML/XML, CSS, Ruby, Rust, PHP, x86 assembly, Mermaid, and the Haiku
  formats Jamfile, `.rdef` and HaikuPorts recipes
- lists and quotes continue when you press Enter; Enter on an empty item
  ends the list
- local images shown in the preview (paths relative to the document)
- outline of the headings (View > Show outline) to jump around the document
- find and replace (Edit > Find…, Alt+F): plain text, wildcards (`*` and
  `?`) or regular expressions, with or without matching case; Find next
  (Alt+G), Find previous (Alt+Shift+G), Find selection (Alt+E), Replace…
  (Alt+R) and Replace all, undone in one step
- interface in English, Spanish, French, Japanese and Brazilian Portuguese;
  follows the system language by default, or the one chosen in
  **File > Preferences…**. The Japanese translation is preliminary and
  welcomes review by native speakers ([issue #37](https://github.com/drmwndr/bemarkdown/issues/37))

Next: see the [issues](https://github.com/drmwndr/bemarkdown/issues).

## Building

On Haiku, install the development tools once:

    pkgman install gcc haiku_devel makefile_engine

Then, in the project folder:

    make
    objects.*/BeMarkDown

`make` builds the application and embeds the translations in it.

To make the installable package (`bemarkdown-<version>-<arch>.hpkg`):

    sh packaging/build-package.sh

It builds the application from scratch and writes the package to the project
folder. Install it by double-clicking it, or with `pkgman install`.

## Translating

Translations are plain text files in `locales/`. See
[docs/TRANSLATING.md](docs/TRANSLATING.md); no programming knowledge is needed.

## Adding a language

Each highlighted language is a small text file in `languages/`. See
[docs/LANGUAGES.md](docs/LANGUAGES.md); no programming knowledge is needed.

## License

GNU General Public License v3.0. See [LICENSE](LICENSE).

Includes [md4c](https://github.com/mity/md4c) by Martin Mitáš, under the MIT
license (see [src/md4c/LICENSE.md](src/md4c/LICENSE.md)).

---

## Português (Brasil)

Um editor de Markdown nativo para o [Haiku](https://www.haiku-os.org),
inspirado nas diretrizes de design do BeOS.

### Situação

Versão 1.0. Veja as [notas da versão](docs/RELEASE-NOTES.md#português-brasil).
O BeMarkDown tem uma janela por documento, menus Arquivo e Editar com
atalhos no estilo BeOS, barra de ferramentas e menu Formatar (títulos, negrito,
itálico, tachado, código, listas, citação, link, linha horizontal e tabela), escolha
da fonte de exibição (monoespaçada, serifada ou sem serifa), opção de ver a
formatação enquanto edita (Exibir > Mostrar formatação), com os símbolos do
Markdown escondidos fora da linha em edição, tela dividida com o Markdown
renderizado ao lado (Exibir > Mostrar visualização), realce de sintaxe nos
blocos de código (C/C++, Python, shell, JavaScript, JSON, YAML, SQL, HTML,
CSS, Ruby, Rust, PHP, assembly, Mermaid, Jamfile, `.rdef` e receitas do
HaikuPorts),
buscar e substituir (Editar > Buscar…, Alt+F; texto simples, coringas `*` e
`?` ou expressão regular, com ou sem diferenciar maiúsculas), abertura de arquivos pelo Tracker, salvamento como
`text/markdown`, aviso de alterações não salvas e interface em português,
inglês, espanhol, francês e japonês (segue o idioma do sistema ou o escolhido
em **Arquivo > Preferências…**). A tradução para o japonês é preliminar e
aceita revisões de falantes nativos ([issue #37](https://github.com/drmwndr/bemarkdown/issues/37)).

### Como compilar

No Haiku, instale as ferramentas de desenvolvimento uma vez:

    pkgman install gcc haiku_devel makefile_engine

Depois, na pasta do projeto:

    make
    objects.*/BeMarkDown

Para gerar o pacote de instalação (`bemarkdown-<versão>-<arquitetura>.hpkg`):

    sh packaging/build-package.sh

O script compila o aplicativo do zero e grava o pacote na pasta do projeto.
Para instalar, dê um clique duplo no pacote ou use `pkgman install`.

### Como adicionar uma linguagem

Cada linguagem realçada é um pequeno arquivo de texto na pasta `languages/`.
Veja [docs/LANGUAGES.md](docs/LANGUAGES.md#português-brasil); não é preciso
saber programar.

### Como traduzir

As traduções são arquivos de texto simples na pasta `locales/`. Veja
[docs/TRANSLATING.md](docs/TRANSLATING.md#português-brasil); não é preciso saber
programar.
