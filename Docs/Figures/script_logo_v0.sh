#!/bin/bash
# Description: Displays the 'LP²' logo as colored terminal art.
# Usage: ./script_logo.sh

clear

# -- COLORS --
BLUE="\e[1;34m"
RED="\e[1;31m"
RESET="\e[0m"

# -- LOGO & EXPONENT --
echo -e "
${BLUE}▄█████▄${RESET}                                           
${BLUE}███████${RESET}                                   ${RED}▄▄███▄▄${RESET} 
${BLUE}███████${RESET}                                  ${RED}███▀▀▀███${RESET}
${BLUE}███████${RESET}                                  ${RED}▀▀${RESET}    ${RED}▄██${RESET}
${BLUE}███████${RESET}                                      ${RED}▄███▀${RESET}
${BLUE}███████${RESET}           ${BLUE}▄▄███████████████████▄▄▄${RED}▄▄███▀${RESET}  
${BLUE}███████${RESET}          ${BLUE}█████████████████████████${RED}███▄▄▄▄▄█${RESET}
${BLUE}███████${RESET}         ${BLUE}██████████████████████████${RED}▀▀▀▀▀▀▀▀▀${RESET}
${BLUE}███████${RESET}         ${BLUE}███████▀▀▀▀▀▀▀▀▀▀▀▀▀▀██████████${RESET}   
${BLUE}███████${RESET}         ${BLUE}███████${RESET}                ${BLUE}▀████████${RESET}  
${BLUE}███████${RESET}         ${BLUE}███████${RESET}                  ${BLUE}████████${RESET} 
${BLUE}███████${RESET}         ${BLUE}███████${RESET}                   ${BLUE}███████${RESET} 
${BLUE}███████${RESET}         ${BLUE}███████${RESET}                  ${BLUE}████████${RESET} 
${BLUE}███████${RESET}         ${BLUE}███████${RESET}                 ${BLUE}▄███████▀${RESET} 
${BLUE}████████▄${RESET}       ${BLUE}███████${RESET}             ${BLUE}▄▄█████████▀${RESET}  
${BLUE}▀█████████████████████████████████████████████▀${RESET}   
 ${BLUE}▀██████████████████████████████████████████▀${RESET}     
   ${BLUE}▀▀████████████████████████████████████▀▀${RESET}       
       ${BLUE}▀▀▀▀▀▀▀▀▀███████▀▀▀▀▀▀▀▀▀▀▀▀▀▀▀${RESET}            
                ${BLUE}███████${RESET}                           
                ${BLUE}███████${RESET}                           
                ${BLUE}███████${RESET}                           
                ${BLUE}███████${RESET}                           
                ${BLUE}███████${RESET}                           
                ${BLUE}███████${RESET}                           
                ${BLUE}▀█████▀${RESET}                           
"

echo ""
