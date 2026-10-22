#!/bin/bash

: << 'COMMENT'

Submission script for SWE3005

COMMENT


# Usage function
usage() {
    echo "Usage: $0 <Project No.> [check]"
    echo ""
    echo "Examples:"
    echo "  $0 1"        # Project 1 submission
    echo "  $0 2 check"  # Project 2 submission checking
    exit 1
}

# Check if the correct number of arguments is provided
if [ $# -lt 1 ] || [ $# -gt 2 ]; then
    usage
fi

# Check if N is natural number
N="$1"
if ! [[ "$N" =~ ^[0-9]+$ ]]; then
    echo "Error: Project number must be a natural number."
    usage
fi

PROJECT_DIR="Project${N}"
PROJ_NAME="proj${N}"
SUBMIT_BIN="../comp_arch/bin/submit"
CHECK_BIN="../comp_arch/bin/check-submission"

# [check] option
if [ $# -eq 2 ]; then
    OP="$2"
    if [ "$OP" = "check" ]; then
        echo "======================================"
        echo "  Checking submission for ${PROJ_NAME}"
        echo "======================================"

        if [ ! -f "$CHECK_BIN" ]; then
            echo "Error: Check submission binary not found at $CHECK_BIN"
            exit 1
        fi

        $CHECK_BIN "$PROJ_NAME"
        exit $?
    else
        echo "Error: Unknown option '$OP'."
        usage
    fi
fi

# Preparing for submission
echo "======================================"
echo "  Submitting ${PROJ_NAME}"
echo "======================================"

# Check if ProjectN directory exists
if [ ! -d "$PROJECT_DIR" ]; then
    echo "Error: Directory '$PROJECT_DIR' does not exist."
    exit 1
fi
echo "- Project directory '$PROJECT_DIR' found."

# Check if ProjectN/Makefile exists
if [ ! -f "${PROJECT_DIR}/Makefile" ]; then
    echo "Error: Makefile not found in '$PROJECT_DIR'."
    exit 1
fi
echo "- Makefile found in '$PROJECT_DIR'."

# Check if uncommitted changes exist
# using git rev-parse --is-inside-work-tree to ensure we are in a git repository
if git rev-parse --is-inside-work-tree > /dev/null 2>&1; then
    UNCOMMITTED=$(git status --porcelain "$PROJECT_DIR")
    if [ -n "$UNCOMMITTED" ]; then
        echo ""
        echo "[Warning] Uncommitted changes detected!"
        echo "---------------------------------------"
        git status -s "$PROJECT_DIR"
        echo "---------------------------------------"
        read -p "Do you want to continue with uncommitted changes? (y/n): " git_confirm
        case "$git_confirm" in
            [yY][eE][sS]|[yY])
                echo "- Proceeding with uncommitted changes."
                ;;
            *)
                echo ""
                echo "- Submission cancelled due to uncommitted changes."
                exit 1
                ;;
        esac
    else
        echo "- No uncommitted changes detected in '$PROJECT_DIR'."
    fi
fi

# Check if make command works
echo ""
echo "---------------------------------------"
echo "  Running 'make'"
echo "---------------------------------------"
if ! make -C "$PROJECT_DIR"; then
    echo "Error: 'make' command failed in '$PROJECT_DIR'."
    exit 1
fi
echo "- 'make' command succeeded."

# Run make clean and check directory
echo ""
echo "---------------------------------------"
echo "  Running 'make clean'"
echo "---------------------------------------"
if ! make -C "$PROJECT_DIR" clean; then
    echo "Error: 'make clean' command failed in '$PROJECT_DIR'."
    exit 1
fi
echo "- 'make clean' command succeeded."

echo ""
echo "---------------------------------------"
echo "  Checking directory contents"
echo "---------------------------------------"
ls -la "$PROJECT_DIR"
echo "---------------------------------------"

# Manual check for submission
echo ""
echo "- Please review the directory contents above."
read -p "Submit ${PROJ_NAME}? (y/n): " confirm
case "$confirm" in
    [yY][eE][sS]|[yY])
        echo "- Submitting ${PROJ_NAME}..."
        if [ ! -f "$SUBMIT_BIN" ]; then
            echo "Error: Submit binary not found at $SUBMIT_BIN"
            exit 1
        fi
        $SUBMIT_BIN "$PROJ_NAME" "$PROJECT_DIR"
        ;;
    *)
        echo ""
        echo "- Submission cancelled."
        exit 0
        ;;
esac
