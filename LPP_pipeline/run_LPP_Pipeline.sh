#!/bin/bash
# ==============================================================================
# Lidar Processing Pipeline (LPP) Analysis Runner v1.0
# ==============================================================================
# ==============================================================================

clear

# -- LOGO --
LOGO="H4sICFqaQ2oCA2xvZ29fNzUudHh0AO2aTQ6CMBBG971CNz1CBZuY9Cg9A3dg4Rk4oCeRBYoiEApIdOYR3UyexZn5+PoTnHM2lZdYRB9PoYxFCNWtudrkq73ibtFlRv6ITefhiPXonf4ZpDorq9ONUXjfftvPQId9vBv7FaxHwb3iGTd8PCE0eFGDnz9ZX/MpkCYc/qDhbC5j+lVRFUB14HETOGspDAcQMN+ZNq8uF3vdznH8TnjyxPGrTfLpz+gwCrFbesV9RdVyD6r0NhZVo2pUjapR9U9tw1SLeNWLAUIl/7WXKrQqaX5Bz6YeEBAQUMgcaiYmUSoICAgI+LnrMLoPkAABdRvAmwkoOFIka7Ima9VZS0xy/roDNkQABLI3AAA="
echo -e "$(echo "$LOGO" | base64 -d | gunzip)"
echo ""

# ANSI Color Codes
CLR_RESET="\033[0m"
CLR_BOLD="\033[1m"
CLR_DIM="\033[2m"
CLR_HEADER="\033[1;36m"   # Bold Cyan
CLR_SUCCESS="\033[1;32m"  # Bold Green
CLR_INFO="\033[1;34m"     # Bold Blue
CLR_WARN="\033[1;33m"     # Bold Yellow
CLR_ERROR="\033[1;31m"    # Bold Red
CLR_SUB="\033[1;35m"      # Bold Magenta

# Helper Functions for Pretty Printing
print_header() {
    echo -e "\n${CLR_HEADER}====================================================================${CLR_RESET}"
    echo -e "${CLR_HEADER}  $1 ${CLR_RESET}"
    echo -e "${CLR_HEADER}====================================================================${CLR_RESET}"
}

print_section() {
    echo -e "\n${CLR_SUB}---> $1${CLR_RESET}"
}

print_info() {
    echo -e "  ${CLR_INFO}[INFO]${CLR_RESET} $1"
}

print_success() {
    echo -e "  ${CLR_SUCCESS}[OK]${CLR_RESET} $1"
}

print_warn() {
    echo -e "  ${CLR_WARN}[WARN]${CLR_RESET} $1"
}

print_error() {
    echo -e "  ${CLR_ERROR}[ERROR]${CLR_RESET} $1"
}

lower() {
  echo "$1" | tr '[:upper:]' '[:lower:]'
}

# --- 1. Loading Settings ---
print_header "LPP RUN SETTINGS INITIALIZATION"

trim() {
    local s="$1"
    s="${s#"${s%%[![:space:]]*}"}"
    s="${s%"${s##*[![:space:]]}"}"
    printf '%s' "$s"
}

load_settings_conf() {
    local conf_file="$1"
    local line key val
    while IFS= read -r line || [ -n "$line" ]; do
        line="${line%$'\r'}"
        line="$(trim "$line")"
        [[ -z "$line" || "$line" == \#* ]] && continue
        [[ "$line" != *=* ]] && continue

        key="$(trim "${line%%=*}")"
        val="$(trim "${line#*=}")"

        if [[ "$val" =~ ^\"([^\"]*)\"([[:space:]]*(#.*)?)?$ ]]; then
            val="${BASH_REMATCH[1]}"
        elif [[ "$val" =~ ^\'([^\']*)\'([[:space:]]*(#.*)?)?$ ]]; then
            val="${BASH_REMATCH[1]}"
        else
            val="$(trim "${val%%#*}")"
        fi

        case "$key" in
            L0) L0="$val" ;;
            L1) L1="$val" ;;
            L2) L2="$val" ;;
            PATH_IN) PATH_IN="$val" ;;
            FILE_CONF) FILE_CONF="$val" ;;
        esac
    done < "$conf_file"
}

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
LPP_ROOT="$(dirname "$SCRIPT_DIR")"
LPP_CORE="${LPP_ROOT}/LPP_core"

SETTINGS_FILE="${SCRIPT_DIR}/LPP_Pipeline_Settings.conf"
if [ $# -gt 0 ]; then
    SETTINGS_FILE="$1"
fi

if [ -f "$SETTINGS_FILE" ]; then
    print_info "Loading settings from: ${CLR_BOLD}${SETTINGS_FILE}${CLR_RESET}"
    load_settings_conf "$SETTINGS_FILE"
else
    print_error "Settings file not found: $SETTINGS_FILE"
    exit 1
fi

# --- 2. Getting Absolute Paths to Modules ---
print_section "Locating LPP Executable Modules..."

PATH_TO_LPP="${LPP_ROOT}/"
print_info "LPP Root: $PATH_TO_LPP"

# Find paths to modules with fallbacks/checks inside LPP_CORE and LPP_ROOT
L0_SRC=$(find "$LPP_CORE" -maxdepth 2 -name lpp0.cpp -print -quit)
L1_SRC=$(find "$LPP_CORE" -maxdepth 2 -name lpp1.cpp -print -quit)
L2_SRC=$(find "$LPP_CORE" -maxdepth 2 -name lpp2.cpp -print -quit)
PLOT_SRC=$(find "$LPP_ROOT" -maxdepth 2 -name plot_LPP.py -print -quit)

if [ -n "$L0_SRC" ]; then
    PATH_TO_L0="$(dirname "$(realpath "$L0_SRC")")/"
    print_success "Found L0 module path: $PATH_TO_L0"
else
    print_warn "Could not find lpp0.cpp. Defaulting L0 path to LPP_core/LPP_L0."
    PATH_TO_L0="${LPP_CORE}/LPP_L0/"
fi

if [ -n "$L1_SRC" ]; then
    PATH_TO_L1="$(dirname "$(realpath "$L1_SRC")")/"
    print_success "Found L1 module path: $PATH_TO_L1"
else
    print_warn "Could not find lpp1.cpp. Defaulting L1 path to LPP_core/LPP_L1."
    PATH_TO_L1="${LPP_CORE}/LPP_L1/"
fi

if [ -n "$L2_SRC" ]; then
    PATH_TO_L2="$(dirname "$(realpath "$L2_SRC")")/"
    print_success "Found L2 module path: $PATH_TO_L2"
else
    print_warn "Could not find lpp2.cpp. Defaulting L2 path to LPP_core/LPP_L2."
    PATH_TO_L2="${LPP_CORE}/LPP_L2/"
fi

if [ -n "$PLOT_SRC" ]; then
    PATH_TO_LPP_PLOT="$(dirname "$(realpath "$PLOT_SRC")")/"
    print_success "Found Python Plot module path: $PATH_TO_LPP_PLOT"
else
    print_warn "Could not find plot_LPP.py. Defaulting Plot path to LPP_plots."
    PATH_TO_LPP_PLOT="${LPP_ROOT}/LPP_plots/"
fi

# --- 3. Python Virtualenv Detection ---
print_section "Detecting Python environment..."
PYTHON_CMD="python3"
if [ -x "${LPP_CORE}/lidar_env/bin/python3" ]; then
    PYTHON_CMD="${LPP_CORE}/lidar_env/bin/python3"
    print_success "Using LPP Virtualenv: $PYTHON_CMD"
elif [ -x "./lidar_env/bin/python3" ]; then
    PYTHON_CMD="./lidar_env/bin/python3"
    print_success "Using Local Virtualenv: $PYTHON_CMD"
else
    print_info "No local virtual environment found. Using system $PYTHON_CMD"
fi

# --- 4. Input Configuration and Validation ---
print_header "VALIDATING CONFIGURATION & INPUT PATHS"

if [ -z "$PATH_IN" ]; then
    print_error "PATH_IN variable is not defined in settings."
    exit 1
fi

if [ -z "$FILE_CONF" ] || [ ! -f "$FILE_CONF" ]; then
    print_error "FILE_CONF is not defined or file not found: $FILE_CONF"
    exit 1
fi

print_info "Configured Input Path (PATH_IN): $PATH_IN"
print_info "Configured Parameters File (FILE_CONF): $FILE_CONF"
print_info "Active Levels: L0=$(lower "$L0") | L1=$(lower "$L1") | L2=$(lower "$L2")"

TARGET_DATA_DIRS=()
TARGET_DARK_MODES=()
TARGET_DARK_DIRS=()

add_target() {
    TARGET_DATA_DIRS+=("$1")
    TARGET_DARK_MODES+=("$2")
    TARGET_DARK_DIRS+=("$3")
}

discover_targets() {
    local dir="${1%/}"
    local depth="${2:-0}"
    [ -z "$dir" ] && dir="/"
    local base
    base=$(basename "$dir")

    # Skip output and dark_current directories
    if [ "$base" = "LPP_OUT" ] || [ "$base" = "dark_current" ]; then
        return 0
    fi

    # Measurement folder containing 'data' (and optionally 'dark_current')
    if [ -d "${dir}/data" ]; then
        local data_dir="${dir}/data"
        local dark_dir="${dir}/dark_current"
        local dark_mode="comment"
        if [ -d "$dark_dir" ]; then
            dark_mode="set"
        else
            dark_dir=""
        fi

        local has_files=0
        if [ -n "$(find "$data_dir" -maxdepth 1 -type f -print -quit 2>/dev/null)" ]; then
            has_files=1
        fi

        local subdirs=()
        while IFS= read -r -d '' sub; do
            local sub_base
            sub_base=$(basename "$sub")
            if [ "$sub_base" != "LPP_OUT" ]; then
                subdirs+=("$sub")
            fi
        done < <(find "$data_dir" -mindepth 1 -maxdepth 1 -type d -print0 2>/dev/null | sort -z)

        if [ "$has_files" -eq 0 ] && [ ${#subdirs[@]} -gt 0 ]; then
            for sub in "${subdirs[@]}"; do
                add_target "$sub" "$dark_mode" "$dark_dir"
            done
        else
            add_target "$data_dir" "$dark_mode" "$dark_dir"
        fi
        return 0
    fi

    # Check for child directories (excluding LPP_OUT and dark_current)
    local child_dirs=()
    while IFS= read -r -d '' child; do
        local child_base
        child_base=$(basename "$child")
        if [ "$child_base" != "LPP_OUT" ] && [ "$child_base" != "dark_current" ]; then
            child_dirs+=("$child")
        fi
    done < <(find "$dir" -mindepth 1 -maxdepth 1 -type d -print0 2>/dev/null | sort -z)

    if [ ${#child_dirs[@]} -gt 0 ]; then
        for child in "${child_dirs[@]}"; do
            discover_targets "$child" $((depth + 1))
        done
    else
        # Leaf folder containing lidar files directly
        if [ -n "$(find "$dir" -maxdepth 1 -type f -print -quit 2>/dev/null)" ]; then
            if [ "$depth" -gt 0 ]; then
                add_target "$dir" "comment" ""
            else
                add_target "$dir" "keep" ""
            fi
        fi
    fi
}

update_dark_files_conf() {
    local conf_file="$1"
    local dark_mode="$2"
    local dark_dir="${3%/}/"

    if [ "$dark_mode" = "keep" ]; then
        return 0
    fi

    if [ "$dark_mode" = "comment" ]; then
        awk '
        {
            if ($0 ~ /^[[:space:]]*PATH_DARK_FILES[[:space:]]*=/) {
                sub(/^[[:space:]]*/, "", $0)
                print "# " $0
            } else {
                print $0
            }
        }' "$conf_file" > "${conf_file}.tmp" && mv "${conf_file}.tmp" "$conf_file"
        print_info "Commented out PATH_DARK_FILES in ${conf_file}"
        return 0
    fi

    if [ "$dark_mode" = "set" ]; then
        awk -v dark_path="$dark_dir" '
        BEGIN {
            has_uncommented = 0
            done = 0
        }
        NR == FNR {
            if ($0 ~ /^[[:space:]]*PATH_DARK_FILES[[:space:]]*=/) {
                has_uncommented = 1
            }
            next
        }
        {
            if (has_uncommented) {
                if ($0 ~ /^[[:space:]]*PATH_DARK_FILES[[:space:]]*=/) {
                    if (!done) {
                        print "PATH_DARK_FILES = " dark_path
                        done = 1
                    } else {
                        sub(/^[[:space:]]*/, "", $0)
                        print "# " $0
                    }
                } else {
                    print $0
                }
            } else {
                if (!done && $0 ~ /^[[:space:]]*#[[:space:]]*PATH_DARK_FILES[[:space:]]*=/) {
                    print "PATH_DARK_FILES = " dark_path
                    done = 1
                } else {
                    print $0
                }
            }
        }
        END {
            if (!done) {
                print "PATH_DARK_FILES = " dark_path
            }
        }' "$conf_file" "$conf_file" > "${conf_file}.tmp" && mv "${conf_file}.tmp" "$conf_file"
        print_info "Set PATH_DARK_FILES = ${dark_dir} in ${conf_file}"
    fi
}

if [ -d "$PATH_IN" ]; then
    print_info "Input path is a DIRECTORY."
    if [[ "$(lower "$L0")" == "no" ]]; then
        print_error "PATH_IN is a directory, so L0 must be set as 'yes' in run settings."
        exit 1
    else
        discover_targets "$PATH_IN"
        if [ ${#TARGET_DATA_DIRS[@]} -eq 0 ]; then
            print_error "No valid input files or measurement folders found in PATH_IN: $PATH_IN"
            exit 1
        fi
        if [[ "$(lower "$L2")" == "yes" ]] && [[ "$(lower "$L1")" == "no" ]]; then
            print_warn "L2 requires L1. Enabling L1 auto-processing."
            L1="yes"
        fi
    fi
elif [ -f "$PATH_IN" ]; then
    print_info "Input path is a FILE."
    if [[ "$(lower "$L0")" == "yes" ]]; then
        print_error "PATH_IN is a file. L0 must be set to 'no' in run settings."
        exit 1
    fi

    if [[ "$(lower "$L1")" == "yes" ]] || [[ "$(lower "$L2")" == "yes" ]]; then
        add_target "$PATH_IN" "keep" ""
    else
        print_error "L1 or L2 must be set to 'yes' to process a file input."
        exit 1
    fi
else
    print_error "PATH_IN does not exist: $PATH_IN"
    exit 1
fi

# --- 4b. Run Summary ---
print_header "PIPELINE RUN SUMMARY"

TARGET_COUNT=${#TARGET_DATA_DIRS[@]}
NORM_PATH_IN="${PATH_IN%/}"
if [ -f "$PATH_IN" ]; then
    RUN_MODE_LABEL="${CLR_SUCCESS}SINGLE FILE${CLR_RESET}"
elif [ "$TARGET_COUNT" -gt 1 ] || { [ "$TARGET_COUNT" -eq 1 ] && [ "${TARGET_DATA_DIRS[0]}" != "$NORM_PATH_IN" ] && [ "${TARGET_DATA_DIRS[0]}" != "${NORM_PATH_IN}/data" ]; }; then
    RUN_MODE_LABEL="${CLR_SUB}BULK MODE${CLR_RESET} (${CLR_BOLD}${TARGET_COUNT}${CLR_RESET} dataset(s))"
else
    RUN_MODE_LABEL="${CLR_SUCCESS}SINGLE DATASET${CLR_RESET}"
fi

fmt_level() {
    if [[ "$(lower "$1")" == "yes" ]]; then
        echo -e "${CLR_SUCCESS}yes${CLR_RESET}"
    else
        echo -e "${CLR_DIM}no${CLR_RESET}"
    fi
}

echo -e "  ${CLR_INFO}Run Mode    :${CLR_RESET} ${RUN_MODE_LABEL}"
echo -e "  ${CLR_INFO}Input Path  :${CLR_RESET} ${CLR_BOLD}${PATH_IN}${CLR_RESET}"
echo -e "  ${CLR_INFO}Config File :${CLR_RESET} ${CLR_BOLD}${FILE_CONF}${CLR_RESET}"
echo -e "  ${CLR_INFO}Levels      :${CLR_RESET} L0=$(fmt_level "$L0") | L1=$(fmt_level "$L1") | L2=$(fmt_level "$L2")"
echo -e "  ${CLR_INFO}Targets (${TARGET_COUNT}):${CLR_RESET}"
for idx in "${!TARGET_DATA_DIRS[@]}"; do
    num=$((idx + 1))
    case "${TARGET_DARK_MODES[$idx]}" in
        set)     dark_tag="${CLR_SUCCESS}[dark: ${TARGET_DARK_DIRS[$idx]}]${CLR_RESET}" ;;
        comment) dark_tag="${CLR_WARN}[dark: disabled]${CLR_RESET}" ;;
        *)       dark_tag="${CLR_DIM}[dark: from conf]${CLR_RESET}" ;;
    esac
    echo -e "    ${CLR_BOLD}${num}.${CLR_RESET} ${TARGET_DATA_DIRS[$idx]} ${dark_tag}"
done

# --- 5. Main Processing Loop ---
print_header "STARTING PIPELINE ANALYSIS"

for idx in "${!TARGET_DATA_DIRS[@]}"; do
    paths_In="${TARGET_DATA_DIRS[$idx]}"
    dark_mode="${TARGET_DARK_MODES[$idx]}"
    dark_dir="${TARGET_DARK_DIRS[$idx]}"

    echo -e "\n${CLR_BOLD}────────────────────────────────────────────────────────────────────${CLR_RESET}"
    echo -e "${CLR_INFO}Processing:${CLR_RESET} ${CLR_BOLD}$paths_In${CLR_RESET}"
    echo -e "${CLR_BOLD}────────────────────────────────────────────────────────────────────${CLR_RESET}"

    PATH_LPP_OUT=""
    update_dark_files_conf "$FILE_CONF" "$dark_mode" "$dark_dir"

    # Setup specific file output names depending on inputs
    # Extract date from path if it matches /YYYYMMDD/data/ or ends with /YYYYMMDD/data
    ANALYZED_DATE=""
    if [[ "$paths_In" =~ /([0-9]{8})/data(/|$) ]]; then
        ANALYZED_DATE="${BASH_REMATCH[1]}"
    fi

        get_output_filename() {
            local input_file="$1"
            local suffix="$2"
            local base=$(basename "$input_file")
            local dir=$(dirname "$input_file")
            local base_no_ext="${base%.*}"
            if [ -n "$ANALYZED_DATE" ] && [[ "$base_no_ext" == data* ]]; then
                base_no_ext="${base_no_ext/#data/$ANALYZED_DATE}"
            fi
            echo "${dir}/${base_no_ext}${suffix}"
        }

        if [[ "$(lower "$L0")" == "yes" ]]; then
            PATH_IN_L0="${paths_In}/"
            PATH_LPP_OUT="${PATH_IN_L0}LPP_OUT/"
            
            print_info "Creating output directory: $PATH_LPP_OUT"
            mkdir -p "$PATH_LPP_OUT"
            
            base_name=$(basename "$paths_In")
            if [ -n "$ANALYZED_DATE" ] && [ "$base_name" = "data" ]; then
                base_name="$ANALYZED_DATE"
            fi
            
            PATH_FILE_OUT_L0="${PATH_LPP_OUT}${base_name}_L0.nc"
            PATH_FILE_IN_L1="$PATH_FILE_OUT_L0"
            PATH_FILE_OUT_L1=$(get_output_filename "$PATH_FILE_IN_L1" "_L1.nc")
            PATH_FILE_OUT_L1_CLOUD_DATA="${PATH_FILE_OUT_L1%.*}_CLOUD_DATA.dat"
            PATH_FILE_IN_L2="$PATH_FILE_OUT_L1"
            PATH_FILE_OUT_L2=$(get_output_filename "$PATH_FILE_IN_L2" "_L2.nc")
        else
            if [[ "$(lower "$L1")" == "yes" ]]; then
                PATH_FILE_IN_L1="$paths_In"
                PATH_FILE_OUT_L1=$(get_output_filename "$PATH_FILE_IN_L1" "_L1.nc")
                PATH_FILE_OUT_L1_CLOUD_DATA="${PATH_FILE_OUT_L1%.*}_CLOUD_DATA.dat"
                
                if [[ "$(lower "$L2")" == "yes" ]]; then
                    PATH_FILE_IN_L2="$PATH_FILE_OUT_L1"
                    PATH_FILE_OUT_L2=$(get_output_filename "$PATH_FILE_IN_L2" "_L2.nc")
                fi
            else
                if [[ "$(lower "$L2")" == "yes" ]]; then
                    PATH_FILE_IN_L2="$paths_In"
                    PATH_FILE_OUT_L2=$(get_output_filename "$PATH_FILE_IN_L2" "_L2.nc")
                fi
            fi
        fi

        PATH_FILE_OUT=""

        # --- RUN LPP0 MODULE ---
        if [[ "$(lower "$L0")" == "yes" ]]; then
            print_section "Running Module LPP0 (Licel -> NetCDF)..."
            print_info "Command: ./lpp0 \"$PATH_IN_L0\" \"$PATH_FILE_OUT_L0\" \"$FILE_CONF\""
            
            (cd "$PATH_TO_L0" && ./lpp0 "$PATH_IN_L0" "$PATH_FILE_OUT_L0" "$FILE_CONF")
            
            if [ $? -eq 0 ]; then
                print_success "Module LPP0 completed successfully."
                PATH_FILE_OUT="$PATH_FILE_OUT_L0"
            else
                print_error "Module LPP0 failed!"
                exit 1
            fi
        fi

        # --- RUN LPP1 MODULE ---
        if [[ "$(lower "$L1")" == "yes" ]]; then
            print_section "Running Module LPP1 (Corrections & Layer Mask)..."
            
            # Clean up old level 1 files
            if [ -f "$PATH_FILE_OUT_L1" ]; then
                print_info "Removing old Level 1 file: $PATH_FILE_OUT_L1"
                rm "$PATH_FILE_OUT_L1"
                sleep 0.5
            fi
            
            if [ -f "$PATH_FILE_IN_L1" ]; then
                print_info "Command: ./lpp1 \"$PATH_FILE_IN_L1\" \"$PATH_FILE_OUT_L1\" \"$FILE_CONF\""
                (cd "$PATH_TO_L1" && ./lpp1 "$PATH_FILE_IN_L1" "$PATH_FILE_OUT_L1" "$FILE_CONF")
                
                if [ $? -eq 0 ]; then
                    print_success "Module LPP1 completed successfully."
                    # Remove L0 intermediate file if generated in this flow
                    if [[ "$(lower "$L0")" == "yes" ]] && [ -f "$PATH_FILE_IN_L1" ]; then
                        rm "$PATH_FILE_IN_L1"
                    fi
                    PATH_FILE_OUT="$PATH_FILE_OUT_L1"
                else
                    print_error "Module LPP1 failed!"
                    exit 1
                fi
            else
                print_error "L1 input file does not exist: $PATH_FILE_IN_L1"
                exit 1
            fi
        fi

        # --- RUN LPP2 MODULE ---
        if [[ "$(lower "$L2")" == "yes" ]]; then
            print_section "Running Module LPP2 (Aerosol Inversion)..."
            
            # Clean up old level 2 files
            if [ -f "$PATH_FILE_OUT_L2" ]; then
                print_info "Removing old Level 2 file: $PATH_FILE_OUT_L2"
                rm "$PATH_FILE_OUT_L2"
                sleep 0.5
            fi
            
            if [ -f "$PATH_FILE_IN_L2" ]; then
                print_info "Command: ./lpp2 \"$PATH_FILE_IN_L2\" \"$PATH_FILE_OUT_L2\" \"$FILE_CONF\""
                (cd "$PATH_TO_L2" && ./lpp2 "$PATH_FILE_IN_L2" "$PATH_FILE_OUT_L2" "$FILE_CONF")
                
                if [ $? -eq 0 ]; then
                    print_success "Module LPP2 completed successfully."
                    # Remove L1 intermediate file if L0-L1-L2 pipeline was run fully
                    if [[ "$(lower "$L1")" == "yes" ]] && [ -f "$PATH_FILE_IN_L2" ]; then
                        rm "$PATH_FILE_IN_L2"
                    fi
                    PATH_FILE_OUT="$PATH_FILE_OUT_L2"
                else
                    print_error "Module LPP2 failed!"
                    exit 1
                fi
            else
                print_error "L2 input file does not exist: $PATH_FILE_IN_L2"
                exit 1
            fi
        fi

        # --- RUN PLOTTING ---
        if [ -n "$PATH_FILE_OUT" ] && [ -f "$PATH_FILE_OUT" ]; then
            print_section "Generating Plots..."
            PATH_FILE_TO_LPP_PLOT="${PATH_TO_LPP_PLOT}plot_LPP.py"
            
            if [ -f "$PATH_FILE_TO_LPP_PLOT" ]; then
                # Determine correct target output folder for plots
                PLOT_OUT_DIR="$PATH_LPP_OUT"
                if [ -z "$PLOT_OUT_DIR" ]; then
                    PLOT_OUT_DIR="$(dirname "$PATH_FILE_OUT")"
                fi
                
                print_info "Command: $PYTHON_CMD \"$PATH_FILE_TO_LPP_PLOT\" \"$PATH_FILE_OUT\" \"$PLOT_OUT_DIR\""
                $PYTHON_CMD "$PATH_FILE_TO_LPP_PLOT" "$PATH_FILE_OUT" "$PLOT_OUT_DIR"
                
                if [ $? -eq 0 ]; then
                    print_success "Plots generated successfully."
                else
                    print_warn "Plotting execution encountered warnings/errors."
                fi
            else
                print_warn "Plot script not found at: $PATH_FILE_TO_LPP_PLOT"
            fi
        fi
done

print_header "LPP PIPELINE RUN COMPLETED"
exit 0
