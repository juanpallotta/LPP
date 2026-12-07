#!/usr/bin/env bash
# Script to run LPP Stats script within its virtual environment

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENV_DIR="${SCRIPT_DIR}/stats_env"

if [ ! -d "${ENV_DIR}" ]; then
    echo "Virtual environment not found. Please run install_lpp_stats.sh first."
    exit 1
fi

echo "Activating virtual environment..."
source "${ENV_DIR}/bin/activate"

# Default to stats_config.conf if no argument is provided
CONFIG_FILE="${1:-stats_config.conf}"

echo "Running lpp_stats.py with config: ${CONFIG_FILE}"
python3 "${SCRIPT_DIR}/lpp_stats.py" "${CONFIG_FILE}"

echo "Deactivating environment..."
deactivate
