#!/bin/bash
# Exit immediately if a command exits with a non-zero status
set -e

# -- LOGO --
LOGO="H4sICFqaQ2oCA2xvZ29fNzUudHh0AO2aTQ6CMBBG971CNz1CBZuY9Cg9A3dg4Rk4oCeRBYoiEApIdOYR3UyexZn5+PoTnHM2lZdYRB9PoYxFCNWtudrkq73ibtFlRv6ITefhiPXonf4ZpDorq9ONUXjfftvPQId9vBv7FaxHwb3iGTd8PCE0eFGDnz9ZX/MpkCYc/qDhbC5j+lVRFUB14HETOGspDAcQMN+ZNq8uF3vdznH8TnjyxPGrTfLpz+gwCrFbesV9RdVyD6r0NhZVo2pUjapR9U9tw1SLeNWLAUIl/7WXKrQqaX5Bz6YeEBAQUMgcaiYmUSoICAgI+LnrMLoPkAABdRvAmwkoOFIka7Ima9VZS0xy/roDNkQABLI3AAA="
echo -e "$(echo "$LOGO" | base64 -d | gunzip)"
echo ""

OS_TYPE="$(uname -s)"

echo "Detecting operating system..."

if [ "${OS_TYPE}" = "Darwin" ]; then
    if [ "$(id -u)" -eq 0 ]; then
        echo "Error: do not run this script as root on macOS."
        echo "Homebrew must be run as your normal user, not with sudo or root privileges."
        exit 1
    fi
    echo "Detected macOS. Installing system dependencies with Homebrew..."
    if ! command -v brew >/dev/null 2>&1; then
        echo "Error: Homebrew is not installed. Please install it first from https://brew.sh/"
        exit 1
    fi
    brew install netcdf netcdf-cxx make gcc python
else
    echo "Detected Linux. Installing system dependencies..."
    # 1. Detect the package manager and install system dependencies
    if command -v apt-get >/dev/null 2>&1; then
        sudo apt-get update
        sudo apt-get install -y libnetcdf-dev libnetcdff-dev libnetcdf-c++4-dev make g++ python3 python3-pip python3-venv
    elif command -v dnf >/dev/null 2>&1; then
        sudo dnf install -y netcdf-devel netcdf-cxx4-devel make gcc-c++ python3 python3-pip
    elif command -v pacman >/dev/null 2>&1; then
        sudo pacman -Sy --noconfirm netcdf netcdf-cxx make gcc python python-pip
    else
        echo "Error: Unsupported package manager. Please install netCDF, make, g++, and python3 manually."
        exit 1
    fi
fi

echo "System dependencies installed successfully."

# 2. Handle Python dependencies using a Virtual Environment
# This is crucial for newer Linux versions and macOS that block global pip installs
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENV_DIR="${SCRIPT_DIR}/lidar_env"
ENV_ABS_DIR="${ENV_DIR}"

if [ -d "$ENV_DIR" ]; then
    if [ ! -x "$ENV_DIR/bin/python3" ] || ! grep -q "VIRTUAL_ENV=${ENV_ABS_DIR}$" "$ENV_DIR/bin/activate" 2>/dev/null; then
        echo "Virtual environment in ${ENV_DIR} is broken or was moved. Recreating..."
        rm -rf "$ENV_DIR"
    fi
fi

if [ ! -d "$ENV_DIR" ]; then
    echo "Creating Python virtual environment in ${ENV_DIR}..."
    python3 -m venv "$ENV_DIR"
fi

echo "Activating virtual environment..."
source "$ENV_DIR/bin/activate"

echo "Installing Python dependencies..."
# Upgrade pip inside the virtual environment
"$ENV_DIR/bin/python3" -m pip install --upgrade pip

# Install all python packages in one go
"$ENV_DIR/bin/python3" -m pip install wget netCDF4 matplotlib scipy numpy pandas sounderpy cdsapi

# 3. Install dependencies for the radiosounding downloader
echo "Installing dependencies for the radiosounding downloader..."
pushd "${SCRIPT_DIR}/LPP_L1/GetRadiosounding" > /dev/null
chmod +x install_rad_wyoming.sh
./install_rad_wyoming.sh
popd > /dev/null

