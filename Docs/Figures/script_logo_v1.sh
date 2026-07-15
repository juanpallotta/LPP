#!/bin/bash

# Define ANSI color codes (Using high-intensity/true colors)
BG_BLUE="\e[48;5;39m"
BG_RED="\e[48;5;196m"
BG_RESET="\e[0m"

# 24x24 Pixel Art Matrix
# ' ' = Blank space, 'B' = Blue, 'R' = Red
logo=(
    "  BB                            "
    "  BB                            "
    "  BB                    RRRR    "
    "  BB                   R    R   "
    "  BB                        R   "
    "  BB         BBBBBBBB      R    "
    "  BB       BB        BB  RRRRR  "
    "  BB      B            B        "
    "  BB      B            B        "
    "  BB      B            B        "
    "  BB      B            B        "
    "  BB      B            B        "
    "  BB      B            B        "
    "  BBBBBBBBBBBBBBBBBBBBBB        "
    "  BBBBBBBBBBBBBBBBBBBBBB        "
    "          B                     "
    "          B                     "
    "          B                     "
    "          B                     "
    "          B                     "
    "          B                     "
    "          B                     "
)

# Clear the screen before drawing
clear

# Loop through the matrix and render each pixel
for row in "${logo[@]}"; do
    for ((i=0; i<${#row}; i++)); do
        char="${row:$i:1}"
        case "$char" in
            "B") echo -ne "${BG_BLUE}  ${BG_RESET}" ;;
            "R") echo -ne "${BG_RED}  ${BG_RESET}" ;;
            *)   echo -ne "  " ;;
        esac
    done
    echo "" # Move to the next line
done