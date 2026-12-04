# BeMarkDown icon

*[Português (Brasil)](#português-brasil) abaixo.*

The application icon follows the style of classic BeOS icons: an isometric
view with thick, solid-looking objects, black outlines, strong colors and light
coming from the top left. It shows a yellow note pad with a red "#" (the
Markdown heading mark) standing on it.

| File | What it is |
|------|------------|
| `make_icon.py` | Draws the icon and writes the two files below. It also updates the `vector_icon` resource in `BeMarkDown.rdef`. |
| `BeMarkDown.svg` | The icon as SVG, to view it or open it in other editors. |
| `BeMarkDown.hvif` | The icon in Haiku Vector Icon Format, the native format used by Tracker and Deskbar. |

## Changing the icon

**With the script** (recommended): edit the shapes or colors in
`make_icon.py`, then run from the repository root:

    python3 artwork/make_icon.py
    make

**With Icon-O-Matic** (Haiku's icon editor):

1. Open Icon-O-Matic and choose **File ▸ Open**, then pick
   `artwork/BeMarkDown.hvif` (or `BeMarkDown.svg`).
2. Edit the icon.
3. Choose **File ▸ Export as ▸ HVIF** and save over `artwork/BeMarkDown.hvif`.
   To update the resource file too, choose **File ▸ Export as ▸ HVIF Source
   Code** and replace the `resource vector_icon { … };` block at the end
   of `BeMarkDown.rdef` with the exported one.
4. Run `make`. If Tracker still shows the old icon, run
   `mimeset -f -apps BeMarkDown`.

Note: if you edit in Icon-O-Matic, the script no longer matches the icon. Say
so in your pull request so the next person knows which file is the source.

## Toolbar icons

The toolbar icons are 16 x 16 pixel art in the style of BeOS R5 mini icons:
flat colors from a small palette, a black outline and a hard shadow. They are
drawn in `make_toolbar_icons.py` as grids of characters, one character per
pixel (the `PALETTE` at the top says which color each letter is). The script
writes one `.png` per icon and a `preview.html` page in `artwork/toolbar/`,
and the `toolbar:<name>` resources in `BeMarkDown.rdef`. With a big system
font, the app enlarges the icons 2 or 3 times, pixel by pixel. To change an
icon, edit its grid in the script, then run:

    python3 artwork/make_toolbar_icons.py
    make

---

## Português (Brasil)

O ícone segue o estilo dos ícones clássicos do BeOS: vista isométrica,
objetos com volume, contorno preto, cores fortes e luz vindo de cima à
esquerda. Ele mostra um bloco de notas amarelo com um "#" vermelho em pé (o
sinal de título do Markdown).

| Arquivo | O que é |
|---------|---------|
| `make_icon.py` | Desenha o ícone e gera os dois arquivos abaixo. Também atualiza o recurso `vector_icon` no `BeMarkDown.rdef`. |
| `BeMarkDown.svg` | O ícone em SVG, para ver ou abrir em outros editores. |
| `BeMarkDown.hvif` | O ícone no formato vetorial do Haiku (HVIF), usado pelo Tracker e pelo Deskbar. |

## Como alterar o ícone

**Pelo script** (recomendado): altere as formas ou cores em `make_icon.py` e
rode, na raiz do repositório:

    python3 artwork/make_icon.py
    make

**Pelo Icon-O-Matic** (o editor de ícones do Haiku):

1. Abra o Icon-O-Matic, escolha **File ▸ Open** e abra
   `artwork/BeMarkDown.hvif` (ou `BeMarkDown.svg`).
2. Faça as alterações.
3. Escolha **File ▸ Export as ▸ HVIF** e salve por cima de
   `artwork/BeMarkDown.hvif`. Para atualizar também o arquivo de recursos,
   escolha **File ▸ Export as ▸ HVIF Source Code** e troque o bloco
   `resource vector_icon { … };` no fim do `BeMarkDown.rdef` pelo exportado.
4. Rode `make`. Se o Tracker ainda mostrar o ícone antigo, rode
   `mimeset -f -apps BeMarkDown`.

Obs.: se você editar no Icon-O-Matic, o script deixa de corresponder ao ícone.
Avise no pull request para que a próxima pessoa saiba qual arquivo é a fonte.

## Ícones da barra de ferramentas

Os ícones da barra são pixel art de 16 x 16, no estilo dos mini-ícones do
BeOS R5: cores chapadas de uma paleta pequena, contorno preto e sombra dura.
Eles são desenhados no `make_toolbar_icons.py` como grades de caracteres, um
caractere por pixel (a `PALETTE` no início diz qual cor é cada letra). O
script gera um `.png` por ícone e a página `preview.html` em
`artwork/toolbar/`, e os recursos `toolbar:<nome>` no `BeMarkDown.rdef`. Com
fonte grande no sistema, o app amplia os ícones 2 ou 3 vezes, pixel a pixel.
Para mudar um ícone, altere a grade dele no script e rode:

    python3 artwork/make_toolbar_icons.py
    make
