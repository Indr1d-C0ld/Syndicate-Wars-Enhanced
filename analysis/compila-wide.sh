#!/bin/bash
set -eu
cd "$(dirname "$0")/work"
source ./env
make -C build -j8
mkdir -p wide
install -m 755 build/src/syndwarsfx wide/syndwarsfx.new
mv -f wide/syndwarsfx.new wide/syndwarsfx
