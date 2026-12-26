#!/bin/bash
# Puts the installed Windows programs, the libraries they need and the licenses
# of these libraries into one zip file. Run it in an MSYS2 shell.
#
# package_windows.sh <build directory> <name of the zip without .zip>

set -euo pipefail

build_dir=$1
name=$2
prefix=${MINGW_PREFIX:?run this script in an MSYS2 shell}

if [ -e "$name" ] || [ -e "$name.zip" ]; then
    echo "ERROR: $name already exists" >&2
    exit 1
fi
cmake --install "$build_dir" --prefix "$name" --strip

# Qt loads the plugins at run time, so no program names them
mkdir -p "$name/platforms" "$name/styles"
cp "$prefix/share/qt6/plugins/platforms/qwindows.dll" "$name/platforms"
cp "$prefix"/share/qt6/plugins/styles/*.dll "$name/styles"

# Libraries need other libraries, so repeat until there is nothing to add.
# What is not in MSYS2 is a part of Windows.
added=1
while [ "$added" -eq 1 ]; do
    added=0
    while read -r library; do
        if [ -f "$prefix/bin/$library" ] && [ ! -f "$name/$library" ]; then
            cp "$prefix/bin/$library" "$name"
            added=1
        fi
    done < <(find "$name" \( -name '*.exe' -o -name '*.dll' \) \
                 -exec objdump -p {} + |
             sed -n 's/^.*DLL Name: *//p' | tr -d '\r' | sort -u)
done

for library in "$name"/*.dll; do
    pacman -Qqo "$prefix/bin/$(basename "$library")"
done | sort -u | while read -r package; do
    short_name=${package#"$MINGW_PACKAGE_PREFIX"-}
    licenses=$prefix/share/licenses/$short_name
    mkdir -p "$name/licenses/$short_name"
    if [ -d "$licenses" ]; then
        cp -r "$licenses/." "$name/licenses/$short_name"
    elif [ "$short_name" = icu ]; then
        # This package has it in another place
        cp "$prefix"/share/icu/*/LICENSE "$name/licenses/icu"
    else
        echo "ERROR: $package has no license files" >&2
        exit 1
    fi
done

zip -qr "$name.zip" "$name"
ls -l "$name" "$name.zip"
