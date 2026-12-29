#! /bin/bash

set -u

BASE_PATH="$(dirname "$0")/../../.."
cd "$BASE_PATH"

GREEN='\033[0;32m'
RED='\033[0;31m'
OFF='\033[0m'
STATUS=0

echo "Compiler should accept..."
echo ""

for test in $(ls src/test/c/accept/); do
	cat "src/test/c/accept/$test" | ".build/storyscript-compiler" >/dev/null 2>&1
	RESULT="$?"
	if [ "$RESULT" == "0" ]; then
		echo -e "    $test, ${GREEN}and it does${OFF} (status $RESULT)"
	else
		STATUS=1
		echo -e "    $test, ${RED}but it rejects${OFF} (status $RESULT)"
	fi
done
echo ""

echo "Compiler should reject..."
echo ""

for test in $(ls src/test/c/reject/); do
	cat "src/test/c/reject/$test" | ".build/storyscript-compiler" >/dev/null 2>&1
	RESULT="$?"
	if [ "$RESULT" != "0" ]; then
		echo -e "    $test, ${GREEN}and it does${OFF} (status $RESULT)"
	else
		STATUS=1
		echo -e "    $test, ${RED}but it accepts${OFF} (status $RESULT)"
	fi
done
echo ""

echo "JSON output should exist..."
echo ""

JSON_TEST_FILE="src/test/c/accept/01-linear-scene"
cat "$JSON_TEST_FILE" | ".build/storyscript-compiler" "$JSON_TEST_FILE" >/dev/null 2>&1
if [ -s ".build/story.json" ]; then
	echo -e "    story.json, ${GREEN}generated${OFF}"
else
	STATUS=1
	echo -e "    story.json, ${RED}missing${OFF}"
fi
echo ""

echo "Compiler should fail when it cannot write the JSON output..."
echo ""

COMPILER="$PWD/.build/storyscript-compiler"
OUTPUT_TEST_FILE="$PWD/src/test/c/accept/01-linear-scene"
OUTPUT_TEST_PATH="$(mktemp -d)"
check_output_failure() {
	(cd "$OUTPUT_TEST_PATH" && "$COMPILER" "$OUTPUT_TEST_FILE" <"$OUTPUT_TEST_FILE" >/dev/null 2>&1)
	RESULT="$?"
	if [ "$RESULT" == "1" ]; then
		echo -e "    $1, ${GREEN}and it fails${OFF} (status $RESULT)"
	else
		STATUS=1
		echo -e "    $1, ${RED}but it does not fail as expected${OFF} (status $RESULT)"
	fi
}
check_output_failure "missing .build folder"
mkdir "$OUTPUT_TEST_PATH/.build"
ln -s /dev/full "$OUTPUT_TEST_PATH/.build/story.json"
check_output_failure "full disk"
rm -r "$OUTPUT_TEST_PATH"
echo ""

echo "Player should restore a saved game at any point..."
echo ""

SAVE_TEST_FILE="src/test/c/accept/14-nested-save"
cat "$SAVE_TEST_FILE" | ".build/storyscript-compiler" "$SAVE_TEST_FILE" >/dev/null 2>&1
SAVE_OUTPUT="$("./.build/storyscript-save-test" ".build/story.json" 2>/dev/null)"
SAVE_RESULT="$?"
if [ "$SAVE_RESULT" == "0" ]; then
	echo -e "    save and load, ${GREEN}restored${OFF} ($SAVE_OUTPUT)"
else
	STATUS=1
	echo -e "    save and load, ${RED}broken${OFF} ($SAVE_OUTPUT)"
fi
echo ""

echo "Player should run a compiled story without crashing..."
echo ""

PLAYER_TEST_FILE="src/test/c/accept/06-graphics"
cat "$PLAYER_TEST_FILE" | ".build/storyscript-compiler" "$PLAYER_TEST_FILE" >/dev/null 2>&1
if [ -n "${DISPLAY:-}" ] || command -v xvfb-run >/dev/null 2>&1; then
	if [ -z "${DISPLAY:-}" ]; then
		xvfb-run --auto-servernum "./.build/storyscript-player" ".build/story.json" >/dev/null 2>&1
	else
		"./.build/storyscript-player" ".build/story.json" >/dev/null 2>&1
	fi
	PLAYER_RESULT="$?"
	if [ "$PLAYER_RESULT" == "0" ]; then
		echo -e "    player exit, ${GREEN}clean${OFF} (status $PLAYER_RESULT)"
	else
		STATUS=1
		echo -e "    player exit, ${RED}crashed${OFF} (status $PLAYER_RESULT)"
	fi
else
	echo -e "    player test, ${GREEN}skipped${OFF} (no xvfb or display)"
fi
echo ""

echo "All done."
exit $STATUS
