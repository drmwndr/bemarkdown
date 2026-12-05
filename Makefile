## BeMarkDown Makefile, based on Haiku's makefile-engine template.
##
## Build the application with the translations embedded:
##     make
## Regenerate locales/en.catkeys after changing translatable strings:
##     make catkeys

NAME = BeMarkDown
TYPE = APP
APP_MIME_SIG = application/x-vnd.BeMarkDown

SRCS = \
	src/App.cpp \
	src/CodeLanguages.cpp \
	src/EditorFont.cpp \
	src/FindWindow.cpp \
	src/MainWindow.cpp \
	src/MarkdownHighlighter.cpp \
	src/MarkdownPreview.cpp \
	src/MarkdownRenderer.cpp \
	src/MarkdownSyntax.cpp \
	src/MarkdownTextView.cpp \
	src/PreferencesWindow.cpp \
	src/SafeSave.cpp \
	src/Settings.cpp \
	src/TableDialog.cpp \
	src/TextEncoding.cpp \
	src/TextSearch.cpp \
	src/md4c/md4c.c

RDEFS = BeMarkDown.rdef
RSRCS =

LIBS = be tracker translation localestub $(STDCPPLIBS)
LIBPATHS =

# BAboutWindow lives in the private interface headers.
SYSTEM_INCLUDE_PATHS = \
	$(shell findpaths -e B_FIND_PATH_HEADERS_DIRECTORY private/interface)
LOCAL_INCLUDE_PATHS = src

OPTIMIZE := SOME

# Languages with a translation in locales/<code>.catkeys.
# To add a language, add its code here (see docs/TRANSLATING.md).
LOCALES = en es fr it ja pt_BR

DEFINES =
WARNINGS = ALL
SYMBOLS :=
DEBUGGER :=
COMPILER_FLAGS =
LINKER_FLAGS =
APP_VERSION :=
DRIVER_PATH =

# Default target: build the app, then embed the translations in it.
all: default bindcatalogs

## Include the Makefile-Engine
DEVEL_DIRECTORY := \
	$(shell findpaths -r "makefile_engine" B_FIND_PATH_DEVELOP_DIRECTORY)
include $(DEVEL_DIRECTORY)/etc/makefile-engine

# Translations can only be embedded once the app is built, also with make -j.
bindcatalogs: default
