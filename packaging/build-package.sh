#!/bin/sh
#
# Builds BeMarkDown and makes its installable Haiku package (.hpkg).
#
# Run it on Haiku, from anywhere:
#     sh packaging/build-package.sh
#
# The package is written to the project folder, for example
# bemarkdown-1.1-1-x86_64.hpkg. Install it by double-clicking it, or with
#     pkgman install ./bemarkdown-1.1-1-x86_64.hpkg

set -e

# The version of the release. The revision counts packages of the same
# version (a new package with only packaging fixes gets revision 2).
VERSION=1.1
REVISION=1

cd "$(dirname "$0")/.."

ARCH=$(getarch)
if [ "$ARCH" = "x86_gcc2" ]; then
	echo "On 32-bit Haiku, run 'setarch x86' first, then this script again."
	exit 1
fi

echo "Building BeMarkDown $VERSION for $ARCH..."
rm -rf objects.*
make

BINARY=$(ls objects.*/BeMarkDown | head -n 1)
if [ ! -f "$BINARY" ]; then
	echo "The build did not produce objects.*/BeMarkDown."
	exit 1
fi

# The files of the package, as they will be installed under /boot/system:
#   apps/BeMarkDown                          the application
#   data/BeMarkDown/languages/*.lang         code highlighting rules
#   data/deskbar/menu/Applications/          entry in the Deskbar menu
#   documentation/packages/bemarkdown/       README and licenses
ROOT=package-build
rm -rf "$ROOT"
mkdir -p "$ROOT/apps" \
	"$ROOT/data/BeMarkDown/languages" \
	"$ROOT/data/deskbar/menu/Applications" \
	"$ROOT/documentation/packages/bemarkdown"

# copyattr also copies the attributes: icon, signature and file types.
copyattr -d "$BINARY" "$ROOT/apps/BeMarkDown"
cp languages/*.lang "$ROOT/data/BeMarkDown/languages/"
ln -s ../../../../apps/BeMarkDown \
	"$ROOT/data/deskbar/menu/Applications/BeMarkDown"
cp README.md LICENSE "$ROOT/documentation/packages/bemarkdown/"
cp src/md4c/LICENSE.md "$ROOT/documentation/packages/bemarkdown/md4c-LICENSE.md"

sed -e "s/@VERSION@/$VERSION-$REVISION/g" \
	-e "s/@APP_VERSION@/$VERSION/g" \
	-e "s/@ARCH@/$ARCH/g" \
	packaging/PackageInfo.in > "$ROOT/.PackageInfo"

PACKAGE="bemarkdown-$VERSION-$REVISION-$ARCH.hpkg"
rm -f "$PACKAGE"
package create -C "$ROOT" "$PACKAGE"
rm -rf "$ROOT"

echo
echo "Done: $PACKAGE"
