#!/bin/sh
set -eu
cd "$(dirname "$0")"
# Only stage public resources. Never serve web/ directly (secrets, SQLite).
mkdir -p public
for file in index.html setup.html app.js style.css reef.png schemes.png; do
  cp "../web/$file" public/
done
