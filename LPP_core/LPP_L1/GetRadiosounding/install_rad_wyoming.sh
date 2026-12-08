#!/bin/bash

# Create or fix virtual environment named "venv"
VENV_ABS_DIR="$(pwd)/venv"
if [ -d "venv" ]; then
    if [ ! -x "venv/bin/python3" ] || ! grep -q "VIRTUAL_ENV=${VENV_ABS_DIR}$" "venv/bin/activate" 2>/dev/null; then
        echo "Virtual environment 'venv' is broken or was moved. Recreating..."
        rm -rf venv
    fi
fi

if [ ! -d "venv" ]; then
    echo "Creating virtual environment 'venv'..."
    python3 -m venv venv
else
    echo "Virtual environment 'venv' already exists."
fi

# Activate the virtual environment
echo "Activating virtual environment..."
source venv/bin/activate

# Install the required dependencies
echo ""
echo ""
echo ""
echo "Installing dependencies from requirements.txt..."
venv/bin/python3 -m pip install --upgrade pip
venv/bin/python3 -m pip install -r requirements.txt

echo "Installation complete."

# deactivate the virtual environment
deactivate


# echo ""
# echo "To use the scripts, activate the virtual environment with:"
# echo "source venv/bin/activate"
# echo "and run: python get_UWyoming_snd.py [arguments]"
# echo ""
# echo "Alternatively, use the run_rad_wyoming.sh wrapper without manually activating the environment:"
# echo "./run_rad_wyoming.sh [arguments]"
# echo ""
# echo "Example execution:"
# echo "./run_rad_wyoming.sh -y 2021 -m 9 -i 0100 -e 0200 -r samer -s 87576"

# Ensure run_rad_wyoming.sh is executable
chmod +x run_rad_wyoming.sh
