#!/bin/bash
set -eu
cd "$(dirname "$0")"
sh assets.sh
umask 077
secrets=$(mktemp -d)
trap 'rm -f "$secrets/keys.json"; rmdir "$secrets"' EXIT
node --input-type=module >"$secrets/keys.json" <<'JS'
import {readFileSync} from 'node:fs';
const read=name=>readFileSync(`../web/.env.${name}`,'utf8').trim();
const TANK_ADMIN=read('admin'), TANK_SETUP_PASSWORD=read('setup');
if(TANK_ADMIN.length<24 || TANK_SETUP_PASSWORD.length<12 || TANK_ADMIN===TANK_SETUP_PASSWORD) throw Error('Check passwords');
console.log(JSON.stringify({TANK_ADMIN,TANK_SETUP_PASSWORD}));
JS
node_modules/.bin/wrangler deploy --secrets-file "$secrets/keys.json"
