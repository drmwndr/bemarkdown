# BeMarkDown

A native Markdown editor for [Haiku](https://www.haiku-os.org), inspired by the
design guidelines of BeOS.

*[Português (Brasil)](#português-brasil) abaixo.*

![BeMarkDown 1.0 with the editor and the preview side by side](docs/screenshot.png)

## Status

Version 1.1. See the [release notes](docs/RELEASE-NOTES.md). BeMarkDown has:

**Editing**
- one window per document, with BeOS-style menus and shortcuts; files open
  from Tracker, the command line or the Open panel
- a toolbar with New, Open and Save, and BeOS-style icons for headings, bold,
  italic, strikethrough, links, quotes, code, indentation, lists, tables and
  horizontal rules; the same commands are in the Format menu, with shortcuts,
  and each one turns on and off and can be undone
- the code button asks for the language of a new code block
- tables of the chosen size, picked on a grid (Format > Table…)
- lists and quotes continue when you press Enter; Enter on an empty item ends
  the list; items can be indented and outdented (Alt+] and Alt+[); Alt+Shift+B
  starts a quote
- find and replace (Edit > Find…, Alt+F): plain text, wildcards (`*` and
  `?`) or regular expressions, with or without matching case; Find next
  (Alt+G), Find previous (Alt+Shift+G), Find selection (Alt+E), Replace…
  (Alt+R) and Replace all, undone in one step
- a status bar with the cursor's line and column and the number of characters

**Seeing the formatting**
- formatting while you edit (View > Show formatting): headings, emphasis,
  code, links, lists and quotes in their fonts and colors; the Markdown
  symbols can be hidden (View > Hide Markdown symbols) and reappear on the
  line being edited
- split view (View > Show preview): the rendered document next to the text,
  updated as you type and scrolled along with the editor; rendering uses
  [md4c](https://github.com/mity/md4c) (GitHub flavored Markdown: tables,
  task lists, strikethrough, autolinks) and shows local images
- outline of the headings (View > Show outline) to jump around the document
- syntax highlighting of code blocks (```` ```python ````), in the editor and
  in the preview: C/C++, Python, shell, JavaScript/TypeScript, JSON, YAML, SQL,
  HTML/XML, CSS, Ruby, Rust, PHP, x86 assembly, Mermaid, and the Haiku
  formats Jamfile, `.rdef` and HaikuPorts recipes
- choice of display font (View > Font): monospaced, serif or sans serif

**Files**
- files are saved as `text/markdown`, safely: the old file is replaced only
  when the new text is completely on the disk
- files that are not in UTF-8 (older Latin-1 or Windows-1252 texts) can be
  converted when they are opened; files over 10 MB open after a warning
- BeMarkDown becomes the application for `.md` and `.markdown` files only
  when no other one is set
- a warning before closing a window with unsaved changes

**Languages and preferences**
- interface in English, Spanish, French, Italian, Japanese and Brazilian
  Portuguese; follows the system language by default, or the one chosen in
  **File > Preferences…**, where the view options used when a window opens
  are also set. The Italian and Japanese translations are preliminary and
  welcome review by native speakers ([issue #37](https://github.com/drmwndr/bemarkdown/issues/37))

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

![O BeMarkDown 1.0 com o editor e a visualização lado a lado](docs/screenshot.png)

### Situação

Versão 1.1. Veja as [notas da versão](docs/RELEASE-NOTES.md#português-brasil).
O BeMarkDown tem:

**Edição**
- uma janela por documento, com menus e atalhos no estilo BeOS; os arquivos
  abrem pelo Tracker, pela linha de comando ou pelo painel Abrir
- barra de ferramentas com Novo, Abrir e Salvar, e ícones no estilo BeOS para
  títulos, negrito, itálico, tachado, link, citação, código, recuo, listas,
  tabela e linha horizontal; os mesmos comandos estão no menu Formatar, com
  atalhos, e cada um liga e desliga e pode ser desfeito
- o botão de código pergunta a linguagem de um bloco novo
- tabelas do tamanho escolhido numa grade (Formatar > Tabela…)
- listas e citações continuam ao apertar Enter; Enter num item vazio encerra a
  lista; os itens podem ganhar e perder recuo (Alt+] e Alt+[); Alt+Shift+B
  começa uma citação
- buscar e substituir (Editar > Buscar…, Alt+F): texto simples, coringas
  (`*` e `?`) ou expressão regular, com ou sem diferenciar maiúsculas; Buscar
  próximo (Alt+G), Buscar anterior (Alt+Shift+G), Buscar seleção (Alt+E),
  Substituir… (Alt+R) e Substituir tudo, desfeito num passo só
- rodapé com a linha e a coluna do cursor e o total de caracteres

**Ver a formatação**
- formatação enquanto edita (Exibir > Mostrar formatação): títulos, ênfase,
  código, links, listas e citações com suas fontes e cores; os símbolos do
  Markdown podem ficar escondidos (Exibir > Esconder símbolos do Markdown) e
  reaparecem na linha em edição
- tela dividida (Exibir > Mostrar visualização): o documento renderizado ao
  lado do texto, atualizado enquanto você digita e rolando junto com o editor;
  usa o [md4c](https://github.com/mity/md4c) (Markdown no estilo do GitHub:
  tabelas, listas de tarefas, tachado, links automáticos) e mostra imagens
  locais
- sumário dos títulos (Exibir > Mostrar sumário) para navegar pelo documento
- realce de sintaxe nos blocos de código, no editor e na visualização: C/C++,
  Python, shell, JavaScript/TypeScript, JSON, YAML, SQL, HTML/XML, CSS, Ruby,
  Rust, PHP, assembly x86, Mermaid e os formatos do Haiku Jamfile, `.rdef` e
  receitas do HaikuPorts
- escolha da fonte de exibição (Exibir > Fonte): monoespaçada, serifada ou sem
  serifa

**Arquivos**
- os arquivos são salvos como `text/markdown`, com segurança: o arquivo antigo
  só é substituído quando o texto novo está todo gravado no disco
- arquivos que não estão em UTF-8 (textos antigos em Latin-1 ou Windows-1252)
  podem ser convertidos ao abrir; arquivos acima de 10 MB abrem depois de um
  aviso
- o BeMarkDown vira o aplicativo dos arquivos `.md` e `.markdown` só quando
  nenhum outro está definido
- aviso antes de fechar uma janela com alterações não salvas

**Idiomas e preferências**
- interface em português, inglês, espanhol, francês, italiano e japonês; segue
  o idioma do sistema ou o escolhido em **Arquivo > Preferências…**, onde também
  ficam as opções de exibição usadas ao abrir uma janela. As traduções para o
  italiano e o japonês são preliminares e aceitam revisões de falantes nativos
  ([issue #37](https://github.com/drmwndr/bemarkdown/issues/37))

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
