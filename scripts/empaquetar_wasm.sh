#!/bin/bash
# Empaqueta el core compilado a WebAssembly con su binding TypeScript para publicarlo en un release de GitHub.
# Lo usan las aplicaciones que consumen el core desde el navegador (por ejemplo, la app de ServiceNow) sin
# compilarlo: descargan este archivo por versión y verifican su SHA-256.
#
# Uso: ./scripts/empaquetar_wasm.sh [versión]   (por defecto, el tag actual o "dev")
#
# Genera dist/ComprobantesElectronicosCore-wasm-<versión>.tar.gz con:
#   cec-wasm/cec.js          factory de Emscripten (MODULARIZE)
#   cec-wasm/cec.wasm
#   cec-wasm/binding/*.ts    binding TypeScript (bindings/typescript/src)
#   cec-wasm/VERSION         versión, ABI de C y commit
set -euo pipefail

PROJECT_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$PROJECT_ROOT"

VERSION="${1:-$(git describe --tags --exact-match 2>/dev/null || echo dev)}"
NOMBRE="ComprobantesElectronicosCore-wasm-$VERSION"

if [ ! -f dist/wasm/cec.js ] || [ ! -f dist/wasm/cec.wasm ]; then
    ./scripts/build_wasm.sh
fi

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT
mkdir -p "$TMP/cec-wasm/binding"
cp dist/wasm/cec.js dist/wasm/cec.wasm "$TMP/cec-wasm/"
cp bindings/typescript/src/*.ts "$TMP/cec-wasm/binding/"
ABI="$(sed -n 's/^export const VERSION_ABI = \([0-9]*\);/\1/p' bindings/typescript/src/wasm.ts)"
{
    echo "version=$VERSION"
    echo "abi=$ABI"
    echo "commit=$(git rev-parse HEAD 2>/dev/null || echo desconocido)"
} > "$TMP/cec-wasm/VERSION"

mkdir -p dist
tar -czf "dist/$NOMBRE.tar.gz" -C "$TMP" cec-wasm
if command -v sha256sum &> /dev/null; then
    SHA="$(sha256sum "dist/$NOMBRE.tar.gz" | cut -d' ' -f1)"
else
    SHA="$(shasum -a 256 "dist/$NOMBRE.tar.gz" | cut -d' ' -f1)"
fi
echo "dist/$NOMBRE.tar.gz"
echo "sha256 $SHA"
