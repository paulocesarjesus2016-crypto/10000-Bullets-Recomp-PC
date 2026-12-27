#!/usr/bin/env bash
# Roda um script bash com toda a saida (stdout + stderr) num arquivo de log.
# Uso: run-port.sh <log> <script.sh> [argumentos...]
# Chamado por scripts/build-game.ps1 com o diretorio atual = backend/.
log="$1"; shift
exec > "$log" 2>&1
echo "[build-game] bash $*"
bash "$@"
