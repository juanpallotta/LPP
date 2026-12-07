#!/usr/bin/env bash
# Script to create virtual environment and install dependencies for LPP Stats analysis

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENV_DIR="${SCRIPT_DIR}/stats_env"

echo "Creating Python virtual environment in ${ENV_DIR}..."
python3 -m venv "${ENV_DIR}"

echo "Activating virtual environment..."
source "${ENV_DIR}/bin/activate"

echo "Upgrading pip..."
pip install --upgrade pip

echo "Installing required dependencies (numpy, matplotlib, netCDF4)..."
pip install numpy matplotlib netCDF4

echo "Deactivating environment..."
deactivate

echo "Installation completed successfully."
