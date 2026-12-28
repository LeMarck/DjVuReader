#!/bin/sh
# Installed by dpkg, invoked through polkit. Never execute package data from a
# user-writable directory as root. The caller passes the open file on stdin.
set -eu
PATH=/usr/sbin:/usr/bin:/sbin:/bin
export PATH
umask 077
test "$(id -u)" = 0
test "${#1}" = 64
case "$1" in *[!0-9a-f]*) exit 1;; esac
dir=$(mktemp -d /var/tmp/djvureader.XXXXXXXX)
trap 'rm -f "$dir/update.deb"; rmdir "$dir"' EXIT
cd "$dir"
head -c 536870913 >update.deb
printf '%s  update.deb\n' "$1" | sha256sum --check --strict -
test "$(dpkg-deb -f update.deb Package)" = djvureader
test "$(dpkg-deb -f update.deb Architecture)" = amd64
version=$(dpkg-deb -f update.deb Version)
test "$version" = "$2-1"
dpkg --compare-versions "$version" gt "$(dpkg-query -W -f='${Version}' djvureader)"
DEBIAN_FRONTEND=noninteractive apt-get -y --no-remove install ./update.deb
