#!/bin/bash
# Pixel art (logo LPP) en colores, fondo transparente, en la terminal
# Datos ya procesados y embebidos - no requiere instalar nada
# Uso: ./print_image.sh

DATA="H4sICMJ2Q2oCA3BpeGVsYXJ0Mi50eHQAk442yFVQkI42sbA2sjawNjQ1tjYyNQULGdCE5JLGbSOVHQE2zsjIwBqMcAkNgMMGk1vwuIJitxCngx5CBFMBbSKDGtFHjhlDwsl4jB1g9xsMPSfTIZUMOyEcoWEwEnyL1c8GNMxNo9YPNeupQQIAYVesYF8KAAA="

echo "$DATA" | base64 -d | gunzip
