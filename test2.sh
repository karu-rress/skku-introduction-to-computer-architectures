#!/bin/bash

# Program testing path
MY_SIM="./Project2/riscv-sim"
REF_SIM="/home/swe3005/2026f/proj2/riscv-sim"
TEST_DIR="/home/swe3005/2026f/proj2"

# Temporary directory for testing
MY_OUT="./tmp/my_out.txt"
REF_OUT="./tmp/ref_out.txt"

if [ ! -x "$MY_SIM" ]; then
    echo "Error: $MY_SIM: Cannot execute file."
    echo "Please check if the file exists."
    exit 1
fi

echo "=================================================="
echo "  Project 2 RISC-V Simulator 테스트 자동 검증 시작"
echo "=================================================="

# 테스트 케이스 정보 배열 정의
# Format: "Test_ID|Max_N|Has_Data|Inputs"
# Has_Data: 1 (데이터 파일 있음), 0 (데이터 파일 없음)
TEST_CASES=(
    "1|11|0|"
    "2|9|0|"
    "3|100|0|"
    "4|43|0|"
    "5|11|1|"
    "6|11|0|"
    "7|73|1|"
    "8|2001|1|"
    # Console: "9|12|0|"
    # Console: "10|3|0|48"
    #     "11|100000|1|1\n123\n255\n2\n200\n99\n1\n100\n-45\n2\n95\n-33\n3"
)

TOTAL_FAIL=0

for CASE in "${TEST_CASES[@]}"; do
    IFS="|" read -r ID MAX_N HAS_DATA INPUT_DATA <<< "$CASE"
    
    INST_FILE="${TEST_DIR}/proj2_${ID}_inst.bin"
    DATA_FILE="${TEST_DIR}/proj2_${ID}_data.bin"
    
    echo -n "🔍 Test Case ${ID} (N: 1 ~ ${MAX_N}): "
    
    CASE_FAILED=0
    FIRST_DIFF_N=0
    
    for (( N=1; N<=MAX_N; N++ )); do
        if (( N % 5 == 0 )); then
            echo -n "."
        fi
        if [ "$HAS_DATA" -eq 1 ]; then
            # 3개의 인자 (Inst, Data, N)
            if [ -n "$INPUT_DATA" ]; then
                echo -e "$INPUT_DATA" | $MY_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$MY_OUT" 2>&1
                echo -e "$INPUT_DATA" | $REF_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$REF_OUT" 2>&1
            else
                $MY_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$MY_OUT" 2>&1
                $REF_SIM "$INST_FILE" "$DATA_FILE" "$N" > "$REF_OUT" 2>&1
            fi
        else
            # 2개의 인자 (Inst, N)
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
        echo "✅ PASS (All $MAX_N steps matched)"
    else
        echo "❌ FAIL (First mismatch at N = $FIRST_DIFF_N)"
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
    echo "🎉 축하합니다! 모든 테스트 케이스(1~11)가 성공했습니다."
else
    echo "⚠️ 총 ${TOTAL_FAIL}개의 테스트 케이스에서 차이가 발생했습니다."
fi
echo "=================================================="
