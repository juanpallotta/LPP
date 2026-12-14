#! /bin/bash

# -- LOGO --
LOGO="H4sICFqaQ2oCA2xvZ29fNzUudHh0AO2aTQ6CMBBG971CNz1CBZuY9Cg9A3dg4Rk4oCeRBYoiEApIdOYR3UyexZn5+PoTnHM2lZdYRB9PoYxFCNWtudrkq73ibtFlRv6ITefhiPXonf4ZpDorq9ONUXjfftvPQId9vBv7FaxHwb3iGTd8PCE0eFGDnz9ZX/MpkCYc/qDhbC5j+lVRFUB14HETOGspDAcQMN+ZNq8uF3vdznH8TnjyxPGrTfLpz+gwCrFbesV9RdVyD6r0NhZVo2pUjapR9U9tw1SLeNWLAUIl/7WXKrQqaX5Bz6YeEBAQUMgcaiYmUSoICAgI+LnrMLoPkAABdRvAmwkoOFIka7Ima9VZS0xy/roDNkQABLI3AAA="
echo -e "$(echo "$LOGO" | base64 -d | gunzip)"
echo ""

# clear

echo ""
echo ""
echo ""
echo ""
echo "Building LPP..."
echo ""

sleep 1

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

echo ""
echo ""
echo ""
echo ""
echo "Building LPP L0..."
echo ""
cd "${SCRIPT_DIR}/LPP_core/LPP_L0/" || exit 1
make -f makefile_lpp0 $1

sleep 1

echo ""
echo ""
echo ""
echo ""
echo "Building LPP L1..."
echo ""
cd "${SCRIPT_DIR}/LPP_core/LPP_L1/" || exit 1
make -f makefile_lpp1 $1

sleep 1

# echo ""
# echo ""
# echo ""
# echo ""
# echo "Building make_cloudDB_LPP..."
# echo ""
# make -f makefile_make_CloudDB_LPP $1

# sleep 1

echo ""
echo ""
echo ""
echo ""
echo "Building LPP L2..."
echo ""
cd "${SCRIPT_DIR}/LPP_core/LPP_L2/" || exit 1
make -f makefile_lpp2 $1

echo ""
echo ""
exit 0

