#!/bin/sh
# dist/completionist-iii-<version>.zip and dist/completionist-vc-<version>.zip from build/ (run tools/build.sh first):
# the plugin, README.md and CHANGELOG.md. PACKAGE_DRAFT=1 names them -draft unless CHANGELOG.md has a heading for
# VERSION and nothing under Unreleased (a release).
set -e
cd "$(dirname "$0")/.."
v=$(tr -d ' \r\n' < VERSION)
suffix=
if [ -n "$PACKAGE_DRAFT" ]; then
	if [ -n "$(awk '/^## /{on = ($0 ~ /^## Unreleased/); next} on && NF' CHANGELOG.md)" ] || ! grep -q "^## $v\b" CHANGELOG.md; then
		suffix=-draft
	fi
fi
rm -rf dist && mkdir -p dist
for g in iii vc; do
	d=dist/completionist-$g-$v$suffix
	mkdir -p $d
	cp build/completionist-$g.asi README.md CHANGELOG.md $d/
	(cd dist && zip -qr completionist-$g-$v$suffix.zip completionist-$g-$v$suffix)
	rm -rf $d
	echo dist/completionist-$g-$v$suffix.zip
done
