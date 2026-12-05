# Release notes / Notas da versão / Notes de version

*[Português (Brasil)](#português-brasil) abaixo. [Français](#français) plus bas.*

## BeMarkDown 1.1 (2026-12-05)

### Fixed
- Copy, Cut, Paste, Select all and Undo work again, from the Edit menu and
  with their shortcuts (Alt+C, Alt+X, Alt+V, Alt+A, Alt+Z). Text can also be
  copied from the preview.
- The Quote shortcut is now **Alt+Shift+B**. Alt+Shift+Q quit the
  application, because Haiku treats any Alt+Q as Quit.
- Files that are not text (programs, images) are refused with a message
  instead of being offered a conversion that only gives garbage.
- A refused or canceled file no longer leaves an empty window behind.

### New
- Italian translation (preliminary, open to review by native speakers).
- Softer New, Open and Save icons, with thinner outlines.
- Preview: light background behind code blocks; quotes in italics, with a
  light background and a bar along every line.
- A separator between Strikethrough and Link, in the toolbar and the Format
  menu.

## BeMarkDown 1.0 (2026-12-04)

The first release of BeMarkDown, a native Markdown editor for Haiku inspired
by the design of BeOS.

![BeMarkDown 1.0 with the editor and the preview side by side](screenshot.png)

### Editing
- One window per document, with BeOS-style menus and shortcuts. Files open
  from Tracker, the command line or the Open panel.
- Toolbar with New, Open and Save, and BeOS-style icons for headings, bold,
  italic, strikethrough, code, lists, quotes, links, horizontal rules and
  tables. The same commands are in the Format menu, with shortcuts; each one
  turns on and off and can be undone.
- The code button asks for the language of a new code block.
- Tables of any size from a grid, like in word processors.
- Lists and quotes continue when you press Enter; Enter on an empty item ends
  the list. Items can be indented and outdented.
- Find and replace: plain text, wildcards (`*` and `?`) or regular
  expressions, with or without matching case. Replace all is undone in one
  step.
- Choice of display font: monospaced, serif or sans serif.
- Status bar with the cursor's line and column and the number of characters.

### Seeing the formatting
- Formatting while you edit: headings, emphasis, code, links, lists and
  quotes in their fonts and colors. The Markdown symbols can be hidden, and
  reappear on the line being edited.
- Split view with the rendered document, updated as you type and scrolled
  along with the editor: GitHub flavored Markdown (tables, task lists,
  strikethrough, autolinks) and local images.
- Outline of the headings, to jump around the document.
- Syntax highlighting of code blocks, in the editor and in the preview:
  C/C++, Python, shell, JavaScript/TypeScript, JSON, YAML, SQL, HTML/XML, CSS,
  Ruby, Rust, PHP, x86 assembly, Mermaid, and the Haiku formats Jamfile,
  `.rdef` and HaikuPorts recipes. Each language is a small text file that
  anyone can add or change ([docs/LANGUAGES.md](LANGUAGES.md)).

### Files and safety
- Saving never leaves a file half written: the text goes to a temporary file
  that replaces the old one only when it is completely on the disk.
- Files that are not in UTF-8 (older Latin-1 or Windows-1252 texts) can be
  converted when they are opened.
- Files over 10 MB open after a warning; files over 100 MB are refused.
- Faster cursor and status bar in large documents.
- Files are saved as `text/markdown`. BeMarkDown becomes the application for
  `.md` and `.markdown` files only when no other one is set.
- Warns before closing a window with unsaved changes.

### Languages
- English, Spanish, French, Japanese and Brazilian Portuguese. BeMarkDown
  follows the system language, or the one chosen in File > Preferences….
- Translations are plain text files ([docs/TRANSLATING.md](TRANSLATING.md)).
  The Japanese translation is preliminary and welcomes review by native
  speakers ([issue #37](https://github.com/drmwndr/bemarkdown/issues/37)).

### Known limitations
- Only Western European encodings (Windows-1252, Latin-1) can be converted
  to UTF-8; older Japanese files (Shift_JIS) are not converted yet.
- Links in the preview can't be clicked yet.

---

## Português (Brasil)

## BeMarkDown 1.1 (05/12/2026)

### Correções
- Copiar, Recortar, Colar, Selecionar tudo e Desfazer voltaram a funcionar,
  pelo menu Editar e pelos atalhos (Alt+C, Alt+X, Alt+V, Alt+A, Alt+Z).
  Também dá para copiar texto da visualização.
- O atalho da Citação agora é **Alt+Shift+B**. Alt+Shift+Q fechava o
  aplicativo, porque o Haiku trata qualquer Alt+Q como Sair.
- Arquivos que não são texto (programas, imagens) são recusados com um aviso,
  em vez de receberem uma oferta de conversão que só gerava lixo.
- Um arquivo recusado ou cancelado não deixa mais uma janela vazia aberta.

### Novidades
- Tradução para o italiano (preliminar, aberta a revisões de falantes
  nativos).
- Ícones de Novo, Abrir e Salvar mais suaves, com contornos mais finos.
- Visualização: fundo claro nos blocos de código; citações em itálico, com
  fundo claro e uma barra ao longo de todas as linhas.
- Separador entre Tachado e Link, na barra de ferramentas e no menu Formatar.

## BeMarkDown 1.0 (04/12/2026)

A primeira versão do BeMarkDown, um editor de Markdown nativo para o Haiku,
inspirado no design do BeOS.

![O BeMarkDown 1.0 com o editor e a visualização lado a lado](screenshot.png)

### Edição
- Uma janela por documento, com menus e atalhos no estilo BeOS. Os arquivos
  abrem pelo Tracker, pela linha de comando ou pelo painel Abrir.
- Barra de ferramentas com Novo, Abrir e Salvar, e ícones no estilo BeOS para
  títulos, negrito, itálico, tachado, código, listas, citação, link, linha
  horizontal e tabela. Os mesmos comandos estão no menu Formatar, com atalhos;
  cada um liga e desliga e pode ser desfeito.
- O botão de código pergunta a linguagem de um bloco novo.
- Tabelas de qualquer tamanho escolhidas numa grade, como nos editores de
  texto.
- Listas e citações continuam ao apertar Enter; Enter num item vazio encerra a
  lista. Os itens podem ganhar e perder recuo.
- Buscar e substituir: texto simples, coringas (`*` e `?`) ou expressões
  regulares, com ou sem diferenciar maiúsculas. Substituir tudo é desfeito
  num passo só.
- Escolha da fonte de exibição: monoespaçada, serifada ou sem serifa.
- Rodapé com a linha e a coluna do cursor e o total de caracteres.

### Ver a formatação
- Formatação enquanto edita: títulos, ênfase, código, links, listas e citações
  com suas fontes e cores. Os símbolos do Markdown podem ficar escondidos e
  reaparecem na linha em edição.
- Tela dividida com o documento renderizado, atualizado enquanto você digita
  e rolando junto com o editor: Markdown no estilo do GitHub (tabelas, listas
  de tarefas, tachado, links automáticos) e imagens locais.
- Sumário dos títulos para navegar pelo documento.
- Realce de sintaxe nos blocos de código, no editor e na visualização: C/C++,
  Python, shell, JavaScript/TypeScript, JSON, YAML, SQL, HTML/XML, CSS, Ruby,
  Rust, PHP, assembly x86, Mermaid e os formatos do Haiku Jamfile, `.rdef` e
  receitas do HaikuPorts. Cada linguagem é um pequeno arquivo de texto que
  qualquer pessoa pode criar ou mudar ([docs/LANGUAGES.md](LANGUAGES.md)).

### Arquivos e segurança
- Salvar nunca deixa um arquivo pela metade: o texto vai para um arquivo
  temporário, que só substitui o antigo quando está todo gravado no disco.
- Arquivos que não estão em UTF-8 (textos antigos em Latin-1 ou Windows-1252)
  podem ser convertidos ao abrir.
- Arquivos acima de 10 MB abrem depois de um aviso; acima de 100 MB, não são
  abertos.
- Cursor e rodapé mais rápidos em documentos grandes.
- Os arquivos são salvos como `text/markdown`. O BeMarkDown vira o aplicativo
  dos arquivos `.md` e `.markdown` só quando nenhum outro está definido.
- Aviso antes de fechar uma janela com alterações não salvas.

### Idiomas
- Português (Brasil), inglês, espanhol, francês e japonês. O BeMarkDown segue
  o idioma do sistema ou o escolhido em Arquivo > Preferências….
- As traduções são arquivos de texto simples ([docs/TRANSLATING.md](TRANSLATING.md)).
  A tradução para o japonês é preliminar e aceita revisões de falantes nativos
  ([issue #37](https://github.com/drmwndr/bemarkdown/issues/37)).

### Limitações conhecidas
- Só as codificações da Europa Ocidental (Windows-1252, Latin-1) podem ser
  convertidas para UTF-8; arquivos japoneses antigos (Shift_JIS) ainda não.
- Os links da visualização ainda não são clicáveis.

---

## Français

## BeMarkDown 1.1 (05/12/2026)

### Corrections
- Copier, Couper, Coller, Tout sélectionner et Annuler fonctionnent de
  nouveau, depuis le menu Édition et avec leurs raccourcis (Alt+C, Alt+X,
  Alt+V, Alt+A, Alt+Z). On peut aussi copier du texte depuis l'aperçu.
- Le raccourci de la Citation est maintenant **Alt+Maj+B**. Alt+Maj+Q
  quittait l'application, car Haiku traite tout Alt+Q comme Quitter.
- Les fichiers qui ne sont pas du texte (programmes, images) sont refusés
  avec un message, au lieu de proposer une conversion qui ne donnait que du
  charabia.
- Un fichier refusé ou annulé ne laisse plus de fenêtre vide.

### Nouveautés
- Traduction en italien (provisoire, ouverte aux relectures de locuteurs
  natifs).
- Icônes Nouveau, Ouvrir et Enregistrer plus douces, aux contours plus fins.
- Aperçu : fond clair derrière les blocs de code ; citations en italique,
  avec un fond clair et une barre le long de chaque ligne.
- Un séparateur entre Barré et Lien, dans la barre d'outils et le menu
  Format.
