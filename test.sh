#!/usr/bin/sh

# set -xe

RED='\033[31m'
GREEN='\033[32m'
YELLOW='\033[33m'
RESET='\033[0m'
BUILD_DIR=build

mkdir -p $BUILD_DIR

TEMP_OUT=$BUILD_DIR/temp_out.txt
touch $TEMP_OUT
TEMP_TEST=$BUILD_DIR/temp_test
TEMP_ERRORS=$BUILD_DIR/temp_error.txt
touch $TEMP_ERRORS

PASS=0
FAIL=0

line () {
	echo "--------------------------------------------------"
}

run() {
	local t=$1
	local o=$2

	gcc -o $TEMP_TEST $t -ggdb > $TEMP_ERRORS 2>&1
	status=$?
	if [ "$status" -eq 0 ]; then
		{ $TEMP_TEST > $TEMP_OUT 2>&1; } 2> /dev/null
		status=$?
		if [ "$status" -eq 0 ]; then
			if [ "$3" = true ]; then
				if cmp -s $o $TEMP_OUT; then
					printf "${GREEN}PASS:${RESET}\t%s\n" "${t}"
					PASS=$(( PASS + 1 ))
				else
					printf "${RED}FAIL:${RESET}\t%s\n" "${t}"
					diff $o $TEMP_OUT
					FAIL=$(( FAIL + 1 ))
				fi
			else
				printf "${GREEN}PASS:${RESET}\t%s\n" "${t}"
				PASS=$(( PASS + 1 ))
			fi
		else
			printf "${RED}FAIL:${RESET}\t%s\n" "${t}"
			echo "> didn't return successfull result"
			printf "${YELLOW}"
			cat $TEMP_OUT
			printf "${RESET}\n"
			FAIL=$(( FAIL + 1 ))
		fi
	else
		printf "${RED}FAIL:${RESET}\t%s\n" "${t}"
		echo "> didn't compile"
		printf "${YELLOW}"
		cat $TEMP_ERRORS
		printf "${RESET}\n"
		FAIL=$(( FAIL + 1 ))
	fi
}

line
for test_dir in tests/*; do
	for t in $test_dir/*.c; do
		out=$(echo "${t%.c}.txt")
		if [ -f $out ]; then
			run $t $out true
		else 
			run $t "" false
		fi
	done
	line
done

printf "result:    ${GREEN}%d - passes    ${RED}%d - fails${RESET}\n" "$PASS" "$FAIL"
line

