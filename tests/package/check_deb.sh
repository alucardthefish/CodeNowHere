#!/usr/bin/env bash
# Installs the given cnh .deb, runs cnh, removes the package and checks that it
# leaves nothing behind. It changes the system: run it as root in a throwaway
# container, as the deb-package job in .github/workflows/ci.yml does.
set -euo pipefail

deb="$1"
package="$(dpkg-deb --field "$deb" Package)"

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

# Everything named cnh or after the package, except in the mounted directories.
cnh_files() {
    find / -xdev \( -iname '*cnh*' -o -iname "*$package*" \) -print
}

[ -z "$(cnh_files)" ] || fail "cnh files exist before the install: $(cnh_files)"

dpkg -i "$deb"

workdir="$(mktemp -d)"
cd "$workdir"
env -u CNH_TEMPLATES -u CNH_EXTDATA cnh this a.py < /dev/null
[ -s a.py ] || fail "cnh did not create a.py"
grep -q 'a\.py' a.py || fail "a.py has no header comment"

dpkg -r "$package"
[ ! -e /usr/share/cnh ] || fail "/usr/share/cnh still exists"
left="$(cnh_files)"
[ -z "$left" ] || fail "files left after removing the package: $left"

echo "OK: $package installs, runs and is removed cleanly"
