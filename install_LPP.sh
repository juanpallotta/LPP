#!/usr/bin/env bash
#
# install_LPP.sh
# Master installation script for LPP (Lidar Processing Pipeline).
# 1. Ensures all shell scripts have executable permissions.
# 2. Installs system & Python dependencies via install_LPP_Dependencies.sh.
# 3. Performs a clean compilation of all LPP_core modules via compileAll.sh.
#

set -euo pipefail

# --- ANSI Colors ---
if [[ -t 1 ]]; then
    RED='\033[0;31m'
    GREEN='\033[0;32m'
    YELLOW='\033[1;33m'
    BLUE='\033[0;34m'
    CYAN='\033[0;36m'
    BOLD='\033[1m'
    RESET='\033[0m'
else
    RED=''
    GREEN=''
    YELLOW=''
    BLUE=''
    CYAN=''
    BOLD=''
    RESET=''
fi

print_header() {
    echo ""
    echo -e "${BLUE}${BOLD}======================================================================${RESET}"
    echo -e "${CYAN}${BOLD}  $1${RESET}"
    echo -e "${BLUE}${BOLD}======================================================================${RESET}"
}

print_step() {
    echo ""
    echo -e "${YELLOW}${BOLD}>>> [$1] $2${RESET}"
}

print_info() {
    echo -e "${CYAN}  [INFO]${RESET} $1"
}

print_success() {
    echo -e "${GREEN}${BOLD}  [OK]${RESET} $1"
}

print_error() {
    echo -e "${RED}${BOLD}  [ERROR]${RESET} $1" >&2
}

trap 'print_error "Installation failed at line $LINENO. Check the output above for details."' ERR

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

DEPS_SCRIPT="${SCRIPT_DIR}/LPP_core/install_LPP_Dependencies.sh"
COMPILE_SCRIPT="${SCRIPT_DIR}/LPP_core/compileAll.sh"

print_header "LPP (Lidar Processing Pipeline) - Full Installer"
print_info "Repository root: ${SCRIPT_DIR}"
print_info "Detected OS: $(uname -s) ($(uname -m))"

# --- Step 1: Executable permissions ---
print_step "1/4" "Setting executable permissions on all .sh scripts..."
find "$SCRIPT_DIR" -type f -name "*.sh" -exec chmod +x {} \;
print_success "Executable permissions updated."

# --- Verify required scripts ---
if [[ ! -f "$DEPS_SCRIPT" ]]; then
    print_error "Missing required script: ${DEPS_SCRIPT}"
    exit 1
fi

if [[ ! -f "$COMPILE_SCRIPT" ]]; then
    print_error "Missing required script: ${COMPILE_SCRIPT}"
    exit 1
fi

# --- Step 2: Install system and Python dependencies ---
print_step "2/4" "Installing system libraries and Python environments (LPP_core/install_LPP_Dependencies.sh)..."
print_info "Note: On Linux, you may be prompted for your sudo password."
"$DEPS_SCRIPT"
print_success "Dependencies installed successfully."

# --- Step 3: Clean previous build artifacts ---
print_step "3/4" "Cleaning previous build objects (LPP_core/compileAll.sh clean)..."
"$COMPILE_SCRIPT" clean
print_success "Previous build artifacts cleaned."

# --- Step 4: Compile all LPP_core modules ---
print_step "4/4" "Compiling all LPP_core modules: lpp0, lpp1, and lpp2 (LPP_core/compileAll.sh)..."
"$COMPILE_SCRIPT"
print_success "All LPP_core modules compiled successfully."

print_header "LPP Installation Complete!"
print_info "Compiled executables are located inside: ${SCRIPT_DIR}/LPP_core/LPP_L{0,1,2}/"
print_info "You can now configure your run in ${SCRIPT_DIR}/LPP_pipeline/LPP_Pipeline_Settings.conf"
print_info "and execute the pipeline with: ./LPP_pipeline/run_LPP_Pipeline.sh"
echo ""
