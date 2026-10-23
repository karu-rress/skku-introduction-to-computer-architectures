#!/bin/bash

# Program testing path
MY_SIM="./Project2/riscv-sim"
REF_SIM="/home/swe3005/2026f/proj2/riscv-sim"
TEST_DIR="/home/swe3005/2026f/proj2"

# Temporary directory for testing
mkdir -p ./tmp
MY_OUT="./tmp/my_out.txt"
REF_OUT="./tmp/ref_out.txt"

if [ ! -x "$MY_SIM" ]; then
    echo "Error: $MY_SIM: Cannot execute file."
    echo "Please check if the file exists."
    exit 1
fi

echo "=================================================="
echo "  Project 2 RISC-V Simulator Testing Script"
echo "=================================================="

# Test cases
# Format: "Test_ID|Max_N|Has_Data|Inputs"
# Has_Data: 1 (Separate data file exist), 0 (Not exist)
TEST_CASES=(
    "1|11|0|"
    "2|9|0|"
    "3|100|0|"
    "4|43|0|"
    "5|11|1|"
    "6|11|0|"
    "7|73|1|"
    "8|2001|1|"
    "9|12|0|"               # Case 9: Console output
    "10#23|3|0|23"          # Case 10: Console input
    "10#54|3|0|54"
    "10#16|3|0|16"
    "10#-642|3|0|-642"
    "10#387|3|0|387"
    "10#2739|3|0|2739"
    "10#9474|3|0|9474"
    "11#seq1|300|1|1\n123\n255\n2\n200\n99\n1\n100\n-45\n2\n95\n-33\n3"
    "11#seq2|300|1|1\n10\n20\n1\n30\n40\n2\n100\n50\n3"
)

TOTAL_FAIL=0

for CASE in "${TEST_CASES[@]}"; do
    IFS="|" read -r ID MAX_N HAS_DATA INPUT_DATA <<< "$CASE"

    FILE_ID="${ID%%#*}"  # Extract the part before '#' for file naming

    INST_FILE="${TEST_DIR}/proj2_${FILE_ID}_inst.bin"
    DATA_FILE="${TEST_DIR}/proj2_${FILE_ID}_data.bin"

    echo -n ">> Test Case ${ID} (N: 1 ~ ${MAX_N}): "

    CASE_FAILED=0
    FIRST_DIFF_N=0

    for (( N=1; N<=MAX_N; N++ )); do
        if (( N % 50 == 0 )); then
            echo -n "."
        fi
        if [ "$HAS_DATA" -eq 1 ]; then
            # (Inst, Data, N)
            if [ -n "$INPUT_DATA" ]; then
                echo -e "$INPUT_DATA" | $MY_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$MY_OUT" 2>&1
                echo -e "$INPUT_DATA" | $REF_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$REF_OUT" 2>&1
            else
                $MY_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$MY_OUT" 2>&1
                $REF_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$REF_OUT" 2>&1
            fi
        else
            # (Inst, N)
            if [ -n "$INPUT_DATA" ]; then
                echo -e "$INPUT_DATA" | $MY_SIM "$INST_FILE" "$N" > "$MY_OUT" 2>&1
                echo -e "$INPUT_DATA" | $REF_SIM "$INST_FILE" "$N" > "$REF_OUT" 2>&1
            else
                $MY_SIM "$INST_FILE" "$N" > "$MY_OUT" 2>&1
                $REF_SIM "$INST_FILE" "$N" > "$REF_OUT" 2>&1
            fi
        fi

        # diff 비교
        if ! diff -q "$MY_OUT" "$REF_OUT" > /dev/null 2>&1; then
            CASE_FAILED=1
            FIRST_DIFF_N=$N
            break
        fi
    done

    if [ $CASE_FAILED -eq 0 ]; then
        echo ">>  PASS (All $MAX_N steps matched)"
    else
        echo ">>  FAIL (First mismatch at N = $FIRST_DIFF_N)"
        TOTAL_FAIL=$((TOTAL_FAIL + 1))

        # Mismatch 상세 내용 보여주기
        echo "   --------------------------------------------------"
        echo "   [Diff at Test Case ${ID}, N = ${FIRST_DIFF_N}]"
        diff -y "$MY_OUT" "$REF_OUT"
        echo "   --------------------------------------------------"
    fi
done

# 임시 파일 삭제
rm -f "$MY_OUT" "$REF_OUT"

echo "=================================================="
if [ $TOTAL_FAIL -eq 0 ]; then
    echo ">>  All test cases passed successfully!"
else
    echo ">>  WARNING: Total ${TOTAL_FAIL} test case(s) failed."
fi
echo "=================================================="
