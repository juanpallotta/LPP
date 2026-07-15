#!/bin/bash
# Description: Displays the 'LP2' logo as colored terminal art (high-res half-block rendering).
# Usage: ./script_logo.sh

clear

# Pixeles ya procesados y comprimidos, usando half-blocks (▀) en truecolor.
# DATA="H4sICAiaQ2oCA2xvZ29fc21vb3RoLnR4dADt3MFtgzAYxfF7VuDCCJQUqRKjMEN2yKEzdMBOUg5EqdIQmdguJvxQuFj/QPKenz8bEHX9/HYY92o4fvRt3/Rv3bFvu+70/fVZDc3pT3s1vN+C582C059MJNlLSRMNBuk4Ha1tmnEfPzfdrph2rid0PVj86SS/wXMcmLt9wQ+59ivdKle3StNb7h48um+yPmEdqfN4xMyVzFzbSmYuMzN4+bCLZQUQuIuFc/qZfMBUzPC8dHg2CgOBwDlwjWl2kVf4VJWYqkIoIBAYXGZ2BsaseVQmlSnXRVhyFe6U8At/vjswBBNWYd3K7VKKpZRWWIU157MNJBNCIRRCIRRC01aPIMw/TyOKovgfUaSXy0LAGZOoFD6Y0Gp/xh9mpnI0BAKBQCDwwQL/8cL/UmHrpV8nMhAIBAKLLGuXwpagtDEACAQC1xnTI2rAtQrkLARbadcNd2l7oe13X3Hp7nHi11sRlahEJSpRiUpUor6cqvWTIgRuPwxLGwTnXgAA"

# 75% IN SIZE OF THE FIRST ONE
DATA="H4sICFqaQ2oCA2xvZ29fNzUudHh0AO2aTQ6CMBBG971CNz1CBZuY9Cg9A3dg4Rk4oCeRBYoiEApIdOYR3UyexZn5+PoTnHM2lZdYRB9PoYxFCNWtudrkq73ibtFlRv6ITefhiPXonf4ZpDorq9ONUXjfftvPQId9vBv7FaxHwb3iGTd8PCE0eFGDnz9ZX/MpkCYc/qDhbC5j+lVRFUB14HETOGspDAcQMN+ZNq8uF3vdznH8TnjyxPGrTfLpz+gwCrFbesV9RdVyD6r0NhZVo2pUjapR9U9tw1SLeNWLAUIl/7WXKrQqaX5Bz6YeEBAQUMgcaiYmUSoICAgI+LnrMLoPkAABdRvAmwkoOFIka7Ima9VZS0xy/roDNkQABLI3AAA="

echo -e "$(echo "$DATA" | base64 -d | gunzip)"
echo ""