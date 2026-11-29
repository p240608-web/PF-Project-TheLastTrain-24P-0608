#!/bin/bash
# Runs every scripted test. Usage (from the project root):  bash docs/run_tests.sh
# Builds the game, runs each data/input_*.txt file and checks the expected result.
set -u
cd "$(dirname "$0")/.." || exit 1
g++ -std=c++17 -Wall -Wextra -Iinclude src/core/*.cpp -o last_train 2>build_warnings.txt
if [ -s build_warnings.txt ]; then echo "BUILD: warnings/errors found"; cat build_warnings.txt; else echo "BUILD: OK (0 warnings, 0 errors)"; fi
rm -f build_warnings.txt
pass=0; fail=0
check() {  # check "name" "pattern" file
  if grep -q -- "$2" "$3"; then echo "PASS  $1"; pass=$((pass+1)); else echo "FAIL  $1   (expected: $2)"; fail=$((fail+1)); fi
}
run() { ./last_train < "data/input_$1.txt" > "/tmp/lt_$1.txt" 2>&1; cp out/game_summary.txt "/tmp/lt_$1_summary.txt" 2>/dev/null; }

run win_full
check "Victory with full score"                 "Final score: 520 / 520" /tmp/lt_win_full.txt
check "Victory resources (Energy 69, Time 1)"   "Energy left: 69    Time left: 1" /tmp/lt_win_full.txt
check "Summary says VICTORY"                    "VICTORY" /tmp/lt_win_full_summary.txt
check "Score check OK in audit"                 "Score check (objectives vs score) : OK" /tmp/lt_win_full_summary.txt
check "Emergency Lift 2 trips used"             "Emergency Lift 2 trips used : 2 of 3" /tmp/lt_win_full_summary.txt
check "Lift 2 repaired (fuse + pass)"           "\[x\] Lift 2 repaired" /tmp/lt_win_full_summary.txt

run win_wrong_code
check "Wrong cabinet code is rejected"          "Wrong code. The cabinet stays locked." /tmp/lt_win_wrong_code.txt
check "Rejected commands cost nothing (same end)" "Energy left: 69    Time left: 1" /tmp/lt_win_wrong_code.txt
check "Audit counts 2 rejected commands"        "Rejected (free)  : 2" /tmp/lt_win_wrong_code_summary.txt

run win_full_from_F4R1
check "Start F4-R1: full 520 victory"           "Final score: 520 / 520    Energy left: 21    Time left: 2" /tmp/lt_win_full_from_F4R1.txt
run win_full_from_F5R1
check "Start F5-R1: full 520 victory"           "Final score: 520 / 520    Energy left: 19    Time left: 1" /tmp/lt_win_full_from_F5R1.txt
for s in F5R2 F5R3 F5R4; do
  run win_min_from_$s
  check "Start $s: victory without Fuse/Pass (480)" "Final score: 480 / 520" /tmp/lt_win_min_from_$s.txt
  check "Start $s: summary says VICTORY"       "VICTORY" /tmp/lt_win_min_from_${s}_summary.txt
done

run invalid
check "Bad floor/room rejected"                 "That room does not exist" /tmp/lt_invalid.txt
check "Bad move syntax rejected"                "Usage: move" /tmp/lt_invalid.txt
check "Unknown command rejected"                "Unknown command" /tmp/lt_invalid.txt
check "No direct passage rejected"              "no direct way" /tmp/lt_invalid.txt
check "Item not in room rejected"               "no Master Key in this room" /tmp/lt_invalid.txt
check "Using item not carried rejected"         "not carrying the Fuse" /tmp/lt_invalid.txt
check "Cabinet only works in F5-R1"             "Security Cabinet is in F5-R1" /tmp/lt_invalid.txt
check "Locked door needs Master Key"            "door is locked. You need the Master Key" /tmp/lt_invalid.txt

run defeat
check "Defeat when Time reaches 0"              "You ran out of Time" /tmp/lt_defeat.txt
check "Summary says DEFEAT"                     "DEFEAT - Time ran out" /tmp/lt_defeat_summary.txt

run defeat_energy
check "Defeat when Energy reaches 0"            "You ran out of Energy" /tmp/lt_defeat_energy.txt
check "Summary says Energy DEFEAT"              "DEFEAT - Energy ran out" /tmp/lt_defeat_energy_summary.txt

run lifts
check "Emergency trip 1 (2 left)"               "Emergency trips left: 2" /tmp/lt_lifts.txt
check "Emergency trip 3 (0 left)"               "Emergency trips left: 0" /tmp/lt_lifts.txt
check "4th Lift 2 trip rejected"                "Lift 2 is out of order" /tmp/lt_lifts.txt

run limits_token
check "Observation Token gives +15 Time (50->65)" "65/100" /tmp/lt_limits_token.txt
run limits_pack
check "Energy never goes above 100"             "100/100" /tmp/lt_limits_pack.txt
check "Only two Energy Packs exist"             "no Energy Pack in this room" /tmp/lt_limits_pack.txt

run puzzle_code
check "Cabinet needs all 3 clues"               "not found all three clue digits" /tmp/lt_puzzle_code.txt
check "Clue digit 7 found by inspection"        "found clue digit 7" /tmp/lt_puzzle_code.txt

run save_load
check "Save works"                              "Game saved to" /tmp/lt_save_load.txt
check "Load restores the saved state"           "Saved game loaded (free action)" /tmp/lt_save_load.txt

# Save in one program run, resume in another
./last_train < data/input_save_part1.txt > /dev/null 2>&1
./last_train < data/input_save_part2.txt > /tmp/lt_part2.txt 2>&1
check "Resume in a new run (inventory kept)"    "Medical Kit  \[2\] Emergency Access Card" /tmp/lt_part2.txt
check "Passenger rescued after resume"          "Passenger rescued!" /tmp/lt_part2.txt

# Corrupted save is refused
cp out/savegame.txt /tmp/lt_save_backup.txt
sed -i 's/^energy: [0-9]*/energy: 999/' out/savegame.txt
printf '2\n3\n' | ./last_train > /tmp/lt_corrupt.txt 2>&1
check "Corrupted save file is refused"          "damaged or not a Last Train save" /tmp/lt_corrupt.txt
cp /tmp/lt_save_backup.txt out/savegame.txt

# Determinism: same input 3 times -> identical screen output and identical summary file
for i in 1 2 3; do ./last_train < data/input_win_full.txt > /tmp/lt_det$i.txt 2>&1; cp out/game_summary.txt /tmp/lt_detsum$i.txt; done
if cmp -s /tmp/lt_det1.txt /tmp/lt_det2.txt && cmp -s /tmp/lt_det2.txt /tmp/lt_det3.txt; then echo "PASS  Determinism: 3 runs give identical console output"; pass=$((pass+1)); else echo "FAIL  Determinism (console)"; fail=$((fail+1)); fi
if cmp -s /tmp/lt_detsum1.txt /tmp/lt_detsum2.txt && cmp -s /tmp/lt_detsum2.txt /tmp/lt_detsum3.txt; then echo "PASS  Determinism: 3 runs give identical game_summary.txt"; pass=$((pass+1)); else echo "FAIL  Determinism (summary)"; fail=$((fail+1)); fi
md5sum /tmp/lt_detsum1.txt /tmp/lt_detsum2.txt /tmp/lt_detsum3.txt

# Leave the official sample run in out/ : savegame (mid-game) + summary (completed run)
./last_train < data/input_save_part1.txt > /dev/null 2>&1
./last_train < data/input_win_full.txt > /dev/null 2>&1
echo; echo "RESULT: $pass passed, $fail failed"
[ "$fail" -eq 0 ]
