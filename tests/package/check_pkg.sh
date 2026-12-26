#!/usr/bin/env bash
# Installs the given cnh .pkg, runs cnh from a new login shell, uninstalls it
# with the commands from README.md and checks that nothing is left. It changes
# the system: run it on a throwaway machine, as the macos-package job in
# .github/workflows/ci.yml does.
set -euo pipefail

pkg="$1"
package_id=com.github.alucardthefish.cnh.cli

fail() {
    echo "FAIL: $*" >&2
    exit 1
}

[ ! -e /usr/local/bin/cnh ] || fail "cnh is installed already"

sudo installer -pkg "$pkg" -target /
pkgutil --files "$package_id" > /dev/null || fail "no receipt for $package_id"

# An empty environment: PATH comes from the system's own shell startup files.
workdir="$(mktemp -d)"
cd "$workdir"
env -i HOME="$HOME" TERM=dumb /bin/zsh -lc \
    'cd "$1" && [ -z "${CNH_TEMPLATES-}" ] && cnh this a.py < /dev/null' zsh "$workdir" \
    || fail "cnh does not run in a new shell"
grep -q 'a\.py' a.py || fail "a.py has no header comment"

sudo rm -r /usr/local/bin/cnh /usr/local/share/cnh
sudo pkgutil --forget "$package_id"
left="$(find /usr/local -iname '*cnh*' -print 2> /dev/null || true)"
[ -z "$left" ] || fail "files left after the uninstall: $left"

echo "OK: the package installs, runs and is removed cleanly"
