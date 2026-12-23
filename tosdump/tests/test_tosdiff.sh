#!/bin/sh
#
# test_tosdiff.sh -- drives the comparator against synthetic dumps (spec T1).
#
# usage: test_tosdiff.sh <build-dir>
set -u

BUILD="${1:?usage: test_tosdiff.sh <build-dir>}"
HERE=$(cd "$(dirname "$0")" && pwd)
TMP="$BUILD/t"
TOSDIFF="$BUILD/tosdiff"
MKDUMP="$BUILD/mkdump"
CASES="$HERE/fixture-vdi.tsv"
CASES2="$HERE/fixture-vdi-other.tsv"

rm -rf "$TMP"
mkdir -p "$TMP"

fails=0
check() {   # check <description> <expected-status> <actual-status>
	if [ "$2" != "$3" ]; then
		echo "  FAIL $1: expected exit $2, got $3"
		fails=$((fails + 1))
	fi
}
grep_out() {   # grep_out <description> <file> <pattern>
	if ! grep -q -- "$3" "$2"; then
		echo "  FAIL $1: output does not mention '$3'"
		echo "  --- output ---"
		sed 's/^/  | /' "$2"
		echo "  --------------"
		fails=$((fails + 1))
	fi
}

echo "tosdiff against synthetic dumps"

# --- reference and an identical copy -----------------------------------
"$MKDUMP" "$TMP/a.bin" "$CASES"                     || { echo "  FAIL mkdump a"; fails=$((fails+1)); }
"$MKDUMP" "$TMP/b.bin" "$CASES"                     || { echo "  FAIL mkdump b"; fails=$((fails+1)); }

# --- validation ---------------------------------------------------------
"$TOSDIFF" --validate "$TMP/a.bin" >"$TMP/val.out" 2>&1
check "validate accepts a well-formed dump" 0 $?
grep_out "validate names the area" "$TMP/val.out" "VDI"

"$TOSDIFF" --validate "$TMP/a.bin" "$CASES" >"$TMP/val2.out" 2>&1
check "validate accepts dump + matching case table" 0 $?

"$TOSDIFF" --validate "$TMP/a.bin" "$CASES2" >"$TMP/val3.out" 2>&1
check "validate rejects a mismatched case table" 2 $?
grep_out "validate explains the CRC mismatch" "$TMP/val3.out" "CRC"

head -c 100 "$TMP/a.bin" > "$TMP/trunc.bin"
"$TOSDIFF" --validate "$TMP/trunc.bin" >"$TMP/val4.out" 2>&1
check "validate rejects a truncated dump" 2 $?

# --- identical dumps compare clean --------------------------------------
"$TOSDIFF" "$CASES" "$TMP/a.bin" "$TMP/b.bin" >"$TMP/same.out" 2>&1
check "identical dumps report no differences" 0 $?
grep_out "clean run says so" "$TMP/same.out" "0 of 3"

# --- one poisoned field differs, and tosdiff names it -------------------
# case index 1 keeps intout[3] poisoned in b, holds 0x0555 in a.
"$MKDUMP" "$TMP/c.bin" "$CASES" intout 1 3 -8531   # 0xDEAD as a signed int16
"$TOSDIFF" "$CASES" "$TMP/a.bin" "$TMP/c.bin" >"$TMP/diff.out" 2>&1
check "a single differing field is reported" 1 $?
grep_out "the field is named, not an offset" "$TMP/diff.out" "intout\[3\]"
grep_out "the case is named by id"           "$TMP/diff.out" "case 4"
grep_out "the case comment is shown"         "$TMP/diff.out" "v_line placeholder"
grep_out "both values are shown"             "$TMP/diff.out" "DEAD"
grep_out "summary counts the cases"          "$TMP/diff.out" "1 of 3"
if grep -q "intout\[0\]" "$TMP/diff.out"; then
	echo "  FAIL equal elements must not be reported"
	fails=$((fails + 1))
fi

# --- an input array that the call must not touch ------------------------
"$MKDUMP" "$TMP/d.bin" "$CASES" ptsin 0 0 999
"$TOSDIFF" "$CASES" "$TMP/a.bin" "$TMP/d.bin" >"$TMP/diff2.out" 2>&1
check "an input-array difference is reported" 1 $?
grep_out "ptsin is named" "$TMP/diff2.out" "ptsin\[0\]"

# --- refusals (spec section 3) ------------------------------------------
"$MKDUMP" "$TMP/crc.bin" "$CASES" --crc 12345678
"$TOSDIFF" "$CASES" "$TMP/a.bin" "$TMP/crc.bin" >"$TMP/ref1.out" 2>&1
check "differing case-table CRC is refused" 2 $?
grep_out "refusal mentions the CRC" "$TMP/ref1.out" "CRC"

"$MKDUMP" "$TMP/area.bin" "$CASES" --area 5
"$TOSDIFF" "$CASES" "$TMP/a.bin" "$TMP/area.bin" >"$TMP/ref2.out" 2>&1
check "differing area is refused" 2 $?
grep_out "refusal mentions the area" "$TMP/ref2.out" "area"

# --- an AES dump: the comment column is column SEVEN, not column five ----
# The stub AES dump and the table it came from are written by test_runner_aes
# earlier in the suite.  A single patched output word is all that is needed to
# make tosdiff print a case header, which is the thing under test here: with
# the five column VDI rule the "comment" would start at the n_addrout column
# and swallow the int_in values.
AESBIN="$BUILD/stub-aes.bin"
AESTSV="$BUILD/stub-aes.tsv"
if [ -f "$AESBIN" ] && [ -f "$AESTSV" ]; then
	cp "$AESBIN" "$TMP/aes-b.bin"
	# record 0, int_out[3]: 32 byte header + offset 76 + 3*2 = 114
	printf '\377\377' | dd of="$TMP/aes-b.bin" bs=1 seek=114 count=2 \
	    conv=notrunc >/dev/null 2>&1

	"$TOSDIFF" "$AESTSV" "$AESBIN" "$TMP/aes-b.bin" >"$TMP/aes.out" 2>&1
	check "an AES difference is reported" 1 $?
	grep_out "the AES field is named"  "$TMP/aes.out" "int_out\[3\]"
	grep_out "the AES case is named by id" "$TMP/aes.out" "case 2"
	grep_out "the AES comment is the comment" "$TMP/aes.out" \
	    "wind_calc WC_WORK"
	if grep -q "0x0FEF" "$TMP/aes.out"; then
		echo "  FAIL the AES case header holds the int_in column, so the"
		echo "       comment was taken with the five column VDI rule"
		fails=$((fails + 1))
	fi

	"$TOSDIFF" --validate "$AESBIN" "$AESTSV" >"$TMP/aesval.out" 2>&1
	check "validate accepts the AES dump against its table" 0 $?
	grep_out "validate names the AES area" "$TMP/aesval.out" "AES"
else
	echo "  FAIL stub AES dump missing: $AESBIN / $AESTSV"
	fails=$((fails + 1))
fi

# --- the raster area: a field that is recorded and never compared --------
#
# contrl[7..14] hold the two MFDB pointers, at the target's own pointer width
# and pointing at the dumper's own buffers.  They cannot be equal across the
# two machines, so a difference there would measure the linker; the field
# descriptor puts them in field class address, which is never compared by
# value.  Prove it end to end: poke one word of a compared field and one word
# of an address field into the same record, and only the first may be
# reported as a value difference.  (The stub's pointers are HOST addresses,
# above 4 GiB on this machine, so the address check reports them -- as
# address verdicts, "contrl_mfdb[7..10]", never as a value line
# "contrl_mfdb[7] ...".)
RASTBIN="$BUILD/stub-raster.bin"
RASTTSV="$BUILD/stub-raster.tsv"
if [ -f "$RASTBIN" ] && [ -f "$RASTTSV" ]; then
	# buf_a[0] is at record offset 1636; contrl[7] is at 8 + 7*2 = 22.
	cp "$RASTBIN" "$TMP/r_a.bin"
	cp "$RASTBIN" "$TMP/r_b.bin"
	printf '\125\125' | dd of="$TMP/r_b.bin" bs=1 seek=$((32 + 1636)) \
	    conv=notrunc status=none
	printf '\052\052' | dd of="$TMP/r_b.bin" bs=1 seek=$((32 + 22)) \
	    conv=notrunc status=none

	"$TOSDIFF" "$RASTTSV" "$TMP/r_a.bin" "$TMP/r_b.bin" >"$TMP/rast.out" 2>&1
	check "the raster dumps differ" 1 $?
	grep_out "the compared buffer word is reported" "$TMP/rast.out" "buf_a\\[0\\]"
	if grep -q "contrl_mfdb\[[0-9]*\] " "$TMP/rast.out"; then
		echo "  FAIL the MFDB pointer slots were compared by value; they"
		echo "       are field class address"
		fails=$((fails + 1))
	fi

	"$TOSDIFF" --validate "$RASTBIN" >"$TMP/rastval.out" 2>&1
	check "validate accepts the raster dump" 0 $?
	grep_out "validate names the raster area" "$TMP/rastval.out" "VDI-RASTER"

	# --- the kept check: the VDI must not change the MFDB pointers ---------
	#
	# Within one side: every address cell of contrl_mfdb (after the call)
	# must equal its twin in contrl_before_mfdb (before the call).  The stub
	# dump is format 3, eight-byte pointers, least significant word first
	# (asserted below): cell 0 = contrl[7..10] at record offset 22, cell 1 =
	# contrl[11..14] at 30; the before twins at 52 and 60.  The stub's own
	# pointers are host addresses that fail the address check, so every cell
	# is first set to 0x1000 (bytes 10 00 00 .. in this word order): the
	# kept check then decides the exit status alone.
	grep_out "the stub raster dump has eight-byte pointers, LSW first" \
	    "$TMP/rastval.out" "pointer 8 bytes, least significant word first"
	# record count, header WORD at offset 10 (od's column layout differs
	# between BSD and GNU, so let the shell split the two bytes)
	set -- $(od -An -tu1 -j10 -N2 "$RASTBIN")
	nrec=$(($1 * 256 + $2))
	cp "$RASTBIN" "$TMP/r_lo.bin"
	r=0
	while [ "$r" -lt "$nrec" ]; do
		for o in 22 30 52 60; do
			printf '\020\000\000\000\000\000\000\000' | dd of="$TMP/r_lo.bin" \
			    bs=1 seek=$((32 + r * 3696 + o)) conv=notrunc status=none
		done
		r=$((r + 1))
	done
	"$TOSDIFF" "$RASTTSV" "$TMP/r_lo.bin" "$TMP/r_lo.bin" >"$TMP/kept0.out" 2>&1
	check "pointers the call left alone pass the kept check" 0 $?
	grep_out "the kept check states what it compared" "$TMP/kept0.out" \
	    "kept check, r_lo.bin: format 3; contrl_mfdb against contrl_before_mfdb, $((nrec * 2)) cells checked, 0 changed by the call"

	# record 0, cell 1 after the call: 0x1000 -> 0x2000.  B only.
	cp "$TMP/r_lo.bin" "$TMP/r_chg.bin"
	printf '\040\000' | dd of="$TMP/r_chg.bin" bs=1 seek=$((32 + 30)) \
	    conv=notrunc status=none
	"$TOSDIFF" "$RASTTSV" "$TMP/r_lo.bin" "$TMP/r_chg.bin" >"$TMP/kept1.out" 2>&1
	check "a pointer the call changed is flagged" 1 $?
	grep_out "the kept violation names the cell and both values" \
	    "$TMP/kept1.out" \
	    "contrl_mfdb\[4..7\] *KEPT r_chg.bin *= 0x0000000000002000, before the call 0x0000000000001000"
	grep_out "the kept violation is counted on its side" "$TMP/kept1.out" \
	    "kept check, r_chg.bin: format 3; .* 1 changed by the call"
	grep_out "the other side stays clean" "$TMP/kept1.out" \
	    "kept check, r_lo.bin: format 3; .* 0 changed by the call"
	grep_out "a kept violation is not a value difference" "$TMP/kept1.out" \
	    "0 of $nrec cases differ"
	grep_out "nor an address violation" "$TMP/kept1.out" \
	    "r_chg.bin: format 3, .* 0 not < 0x80000000"

	# the same change on both sides: no value difference between the two
	# dumps, and still a violation on each -- the check is within one side
	"$TOSDIFF" "$RASTTSV" "$TMP/r_chg.bin" "$TMP/r_chg.bin" >"$TMP/kept2.out" 2>&1
	check "an identical change on both sides is still flagged" 1 $?
	if [ "$(grep -c "1 changed by the call" "$TMP/kept2.out")" != 2 ]; then
		echo "  FAIL the kept check must flag each side on its own"
		fails=$((fails + 1))
	fi

	# a changed BEFORE twin breaks the relation as well
	cp "$TMP/r_lo.bin" "$TMP/r_bef.bin"
	printf '\040\000' | dd of="$TMP/r_bef.bin" bs=1 seek=$((32 + 52)) \
	    conv=notrunc status=none
	"$TOSDIFF" "$RASTTSV" "$TMP/r_lo.bin" "$TMP/r_bef.bin" >"$TMP/kept3.out" 2>&1
	check "a differing before twin is flagged" 1 $?
	grep_out "the before twin's cell is named" "$TMP/kept3.out" \
	    "contrl_mfdb\[0..3\] *KEPT r_bef.bin"

	# format 2: pointer width and word order unknown, so not checkable
	for n in lo chg; do
		cp "$TMP/r_$n.bin" "$TMP/r_v2$n.bin"
		printf '\000\002' | dd of="$TMP/r_v2$n.bin" bs=1 seek=4 \
		    conv=notrunc status=none
		printf '\000\000\000\000' | dd of="$TMP/r_v2$n.bin" bs=1 seek=20 \
		    conv=notrunc status=none
	done
	"$TOSDIFF" "$RASTTSV" "$TMP/r_v2lo.bin" "$TMP/r_v2chg.bin" >"$TMP/kept4.out" 2>&1
	check "format 2: the kept check does not decide the exit status" 0 $?
	grep_out "format 2: the kept check is not checkable" "$TMP/kept4.out" \
	    "kept check, r_v2chg.bin: not checkable"
	if grep -q "KEPT" "$TMP/kept4.out"; then
		echo "  FAIL a format 2 pointer cell was read for the kept check"
		fails=$((fails + 1))
	fi
else
	echo "  FAIL stub raster dump missing: $RASTBIN / $RASTTSV"
	fails=$((fails + 1))
fi

# --- the wide raster area, 32 planes (TASK/V69) --------------------------
#
# A wide table's dump is area 7, VDI-RASTER32, record 5744 bytes, and a
# NewTOS-contract baseline: the report says so, and a narrow (16-plane or
# oracle) dump is never compared with it -- the comparator refuses two
# dumps of different areas.  buf_b[0] of the wide record is at offset 3684.
RAST32BIN="$BUILD/stub-raster32.bin"
RAST32TSV="$BUILD/stub-raster32.tsv"
if [ -f "$RAST32BIN" ] && [ -f "$RAST32TSV" ]; then
	"$TOSDIFF" --validate "$RAST32BIN" "$RAST32TSV" >"$TMP/r32val.out" 2>&1
	check "validate accepts the wide raster dump" 0 $?
	grep_out "validate names the wide area" "$TMP/r32val.out" \
	    "area VDI-RASTER32, 2 records of 5744 bytes"

	cp "$RAST32BIN" "$TMP/r32_a.bin"
	cp "$RAST32BIN" "$TMP/r32_b.bin"
	printf '\125\125' | dd of="$TMP/r32_b.bin" bs=1 seek=$((32 + 3684)) \
	    conv=notrunc status=none
	"$TOSDIFF" "$RAST32TSV" "$TMP/r32_a.bin" "$TMP/r32_b.bin" \
	    >"$TMP/r32.out" 2>&1
	check "two wide dumps are compared" 1 $?
	grep_out "a wide comparison is labelled NewTOS contract" "$TMP/r32.out" \
	    "NewTOS contract (ADR-038, 32-plane setting): no oracle"
	grep_out "the wide buffer word is reported" "$TMP/r32.out" "buf_b\\[0\\]"

	"$TOSDIFF" "$RAST32TSV" "$RASTBIN" "$RAST32BIN" >"$TMP/r32x.out" 2>&1
	check "a narrow dump against a wide one is refused" 2 $?
	grep_out "the refusal names both areas" "$TMP/r32x.out" \
	    "is area VDI-RASTER, .* is area VDI-RASTER32"
	"$TOSDIFF" "$RASTTSV" "$RASTBIN" "$RASTBIN" >"$TMP/r16.out" 2>&1
	if grep -q "NewTOS contract" "$TMP/r16.out"; then
		echo "  FAIL a narrow raster comparison carries the 32-plane label"
		fails=$((fails + 1))
	fi
else
	echo "  FAIL stub wide raster dump missing: $RAST32BIN / $RAST32TSV"
	fails=$((fails + 1))
fi

# --- format 3: the address check (docs/TOS-REFERENCE-DUMPER.md section 3) --
#
# The stub AES dump was written by td_dump_write on this host, so it is
# format 3 and states the host's pointer width and word order.  ap_3resv,
# global[11..12], is record offset 14 + 22 = 36, file offset 68.  On this
# host (little-endian) the LEAST significant WORD comes first, so the LONG
# 0x80000000 is the WORDs 0x0000 0x8000 and 0x7FFFFFFF is 0xFFFF 0x7FFF.
# Asserted first, so a big-endian host fails loudly instead of testing the
# wrong bytes.
if [ -f "$AESBIN" ] && [ -f "$AESTSV" ]; then
	"$TOSDIFF" --validate "$AESBIN" >"$TMP/v3val.out" 2>&1
	check "validate accepts a format 3 dump" 0 $?
	grep_out "validate states the format"      "$TMP/v3val.out" "format 3"
	grep_out "validate states the word order"  "$TMP/v3val.out" "least significant word first"

	cp "$AESBIN" "$TMP/aes-max.bin"
	printf '\377\377\177\377' | dd of="$TMP/aes-max.bin" bs=1 seek=68 \
	    conv=notrunc status=none
	cp "$AESBIN" "$TMP/aes-lim.bin"
	printf '\000\000\200\000' | dd of="$TMP/aes-lim.bin" bs=1 seek=68 \
	    conv=notrunc status=none

	# 0x7FFFFFFF is the largest address there is: passes on both sides,
	# and an address cell is not compared by value, so this is clean
	"$TOSDIFF" "$AESTSV" "$AESBIN" "$TMP/aes-max.bin" >"$TMP/amax.out" 2>&1
	check "an address cell at 0x7FFFFFFF passes" 0 $?
	grep_out "the max case says what it checked" "$TMP/amax.out" \
	    "aes-max.bin: format 3, pointer [48] bytes, least significant word first; 3 address cells checked, 0 not < 0x80000000"
	grep_out "the max case has no value difference" "$TMP/amax.out" "0 of 3"

	# 0x80000000 reads as an error code: its own verdict, not a mismatch
	"$TOSDIFF" "$AESTSV" "$AESBIN" "$TMP/aes-lim.bin" >"$TMP/alim.out" 2>&1
	check "an address cell at 0x80000000 is flagged" 1 $?
	grep_out "the violation names the cell" "$TMP/alim.out" "global\[11..12\]"
	grep_out "the violation shows the value" "$TMP/alim.out" "0x80000000"
	grep_out "the violation is an address verdict" "$TMP/alim.out" \
	    "ADDRESS aes-lim.bin *= 0x80000000, not < 0x80000000"
	grep_out "the violation is not a value difference" "$TMP/alim.out" "0 of 3"
	grep_out "the violation is counted per side" "$TMP/alim.out" \
	    "aes-lim.bin: format 3, .* 3 address cells checked, 1 not < 0x80000000"
	if grep -q "global\[11\] " "$TMP/alim.out"; then
		echo "  FAIL ap_3resv was compared by value"
		fails=$((fails + 1))
	fi

	# --- format 2 stays readable, and says it cannot check ----------------
	# Forge format 2 copies: version WORD 2, and the four bytes format 3
	# uses for pointer width and word order back to zero (reserved in 2).
	for n in a lim; do
		case $n in a) src="$AESBIN" ;; lim) src="$TMP/aes-lim.bin" ;; esac
		cp "$src" "$TMP/aes-v2$n.bin"
		printf '\000\002' | dd of="$TMP/aes-v2$n.bin" bs=1 seek=4 \
		    conv=notrunc status=none
		printf '\000\000\000\000' | dd of="$TMP/aes-v2$n.bin" bs=1 seek=20 \
		    conv=notrunc status=none
	done
	"$TOSDIFF" --validate "$TMP/aes-v2a.bin" "$AESTSV" >"$TMP/v2val.out" 2>&1
	check "validate accepts a format 2 dump" 0 $?
	grep_out "validate states format 2" "$TMP/v2val.out" "format 2"

	"$TOSDIFF" "$AESTSV" "$TMP/aes-v2a.bin" "$TMP/aes-v2lim.bin" >"$TMP/v2v2.out" 2>&1
	check "two format 2 dumps still compare" 0 $?
	grep_out "format 2: the address check is not checkable" "$TMP/v2v2.out" \
	    "aes-v2lim.bin: not checkable"
	grep_out "format 2: both sides say so" "$TMP/v2v2.out" \
	    "aes-v2a.bin: not checkable"
	if grep -q "ADDRESS" "$TMP/v2v2.out"; then
		echo "  FAIL a format 2 address cell was read: width and word order"
		echo "       are not stated, so any reading is a guess"
		fails=$((fails + 1))
	fi

	# --- format 3 against format 2 is refused, either way round ------------
	"$TOSDIFF" "$AESTSV" "$AESBIN" "$TMP/aes-v2a.bin" >"$TMP/v3v2.out" 2>&1
	check "format 3 against format 2 is refused" 2 $?
	grep_out "the refusal names both formats" "$TMP/v3v2.out" \
	    "refusing: stub-aes.bin is format 3, aes-v2a.bin is format 2"
	"$TOSDIFF" "$AESTSV" "$TMP/aes-v2a.bin" "$AESBIN" >"$TMP/v2v3.out" 2>&1
	check "format 2 against format 3 is refused" 2 $?
	grep_out "the refusal names both formats, reversed" "$TMP/v2v3.out" \
	    "refusing: aes-v2a.bin is format 2, stub-aes.bin is format 3"
else
	echo "  FAIL stub AES dump missing: $AESBIN / $AESTSV"
	fails=$((fails + 1))
fi

# --- the AESGLOBAL cells: LONG values and the device class (TOOL79) -----
#
# Two copies of the stub AES dump, shaped as the two machines write it: an
# m68k one (pointer 4, high WORD first, 4 planes) and an AArch64 one (pointer
# 8, low WORD first, 16 planes), ap_private 0x1143 on both.  global[i] of
# record r is at file offset 32 + 120 r + 14 + 2 i.
poke() {   # poke <file> <offset> <octal escapes>
	printf "$3" | dd of="$1" bs=1 seek="$2" conv=notrunc status=none
}
gat() {    # gat <record> <index>: the file offset of global[index]
	echo $((32 + 120 * $1 + 14 + 2 * $2))
}
differs() {   # differs <name> <n of 3 cases> <pattern>: $TMP/<name>.bin against the m68k copy
	"$TOSDIFF" "$AESTSV" "$TMP/g-m68k.bin" "$TMP/$1.bin" >"$TMP/$1.out" 2>&1
	check "AESGLOBAL: $1 is reported" 1 $?
	grep_out "AESGLOBAL: $1, the count" "$TMP/$1.out" "^$2 of 3 cases differ"
	grep_out "AESGLOBAL: $1, the cell" "$TMP/$1.out" "$3"
}
if [ -f "$AESBIN" ] && [ -f "$AESTSV" ]; then
	cp "$AESBIN" "$TMP/g-m68k.bin"
	cp "$AESBIN" "$TMP/g-a64.bin"
	poke "$TMP/g-m68k.bin" 20 '\000\004\000\001'
	poke "$TMP/g-a64.bin"  20 '\000\010\000\002'
	for r in 0 1 2; do
		poke "$TMP/g-m68k.bin" "$(gat $r 3)"  '\000\000\021\103'
		poke "$TMP/g-a64.bin"  "$(gat $r 3)"  '\021\103\000\000'
		poke "$TMP/g-m68k.bin" "$(gat $r 10)" '\000\004'
		poke "$TMP/g-a64.bin"  "$(gat $r 10)" '\000\020'
		poke "$TMP/g-m68k.bin" "$(gat $r 13)" '\000\000\156\021'
		poke "$TMP/g-a64.bin"  "$(gat $r 13)" '\156\021\000\000'
	done

	"$TOSDIFF" "$AESTSV" "$TMP/g-m68k.bin" "$TMP/g-a64.bin" >"$TMP/g.out" 2>&1
	check "AESGLOBAL: equal LONGs and two plane counts are EQUAL" 0 $?
	grep_out "AESGLOBAL: no case differs" "$TMP/g.out" "^0 of 3 cases differ"
	grep_out "AESGLOBAL: the oracle's planes are named" "$TMP/g.out" \
	    "^device cell global\[10\] (ap_planes), g-m68k.bin: 4$"
	grep_out "AESGLOBAL: the other side's planes are named" "$TMP/g.out" \
	    "^device cell global\[10\] (ap_planes), g-a64.bin: 16$"

	# the same WORDs under the wrong word order: every case
	cp "$TMP/g-a64.bin" "$TMP/g-order.bin"
	poke "$TMP/g-order.bin" 22 '\000\001'
	differs g-order 3 "global\[3..4\] .*= 0x00001143 .*= 0x11430000"
	# one record's two WORDs swapped, the header right
	cp "$TMP/g-a64.bin" "$TMP/g-swap.bin"
	poke "$TMP/g-swap.bin" "$(gat 1 3)" '\000\000\021\103'
	differs g-swap 1 "global\[3..4\] .*= 0x00001143 .*= 0x11430000"
	# another ap_private, in either half
	cp "$TMP/g-a64.bin" "$TMP/g-low.bin"
	poke "$TMP/g-low.bin" "$(gat 1 3)" '\021\104'
	differs g-low 1 "global\[3..4\] .*= 0x00001143 .*= 0x00001144"
	cp "$TMP/g-a64.bin" "$TMP/g-high.bin"
	poke "$TMP/g-high.bin" "$(gat 1 4)" '\000\001'
	differs g-high 1 "global\[3..4\] .*= 0x00001143 .*= 0x00011143"
	# the neighbours: each is still compared, under its own index
	for at in 2 5 7 9 13; do
		cp "$TMP/g-a64.bin" "$TMP/g-n$at.bin"
		poke "$TMP/g-n$at.bin" "$(gat 1 $at)" '\001\002'
		case $at in
		2|9) differs "g-n$at" 1 "global\[$at\] .*= 0x0102 (258)" ;;
		*)   differs "g-n$at" 1 "global\[$at..$((at + 1))\] .*= 0x00000102" ;;
		esac
	done

	# the device cell: its own verdict, on either side, no value difference
	cp "$TMP/g-a64.bin" "$TMP/g-dev3.bin"
	for r in 0 1 2; do
		poke "$TMP/g-dev3.bin" "$(gat $r 10)" '\000\003'
	done
	differs g-dev3 0 \
	    "global\[10\] *DEVICE g-dev3.bin *= 0x0003 (3), not 1, 2, 4, 8, 16 or 32"
	grep_out "AESGLOBAL: no plane count, all records counted" \
	    "$TMP/g-dev3.out" "g-dev3.bin: 3 in the first record; 3 of 3 records fail"
	cp "$TMP/g-a64.bin" "$TMP/g-devch.bin"
	poke "$TMP/g-devch.bin" "$(gat 2 10)" '\000\040'
	differs g-devch 0 \
	    "global\[10\] *DEVICE g-devch.bin *= 0x0020 (32), but 16 in the first record"
	"$TOSDIFF" "$AESTSV" "$TMP/g-devch.bin" "$TMP/g-m68k.bin" >"$TMP/gda.out" 2>&1
	check "AESGLOBAL: a device violation on the first side" 1 $?
	"$TOSDIFF" --selfcheck "$AESTSV" "$TMP/g-devch.bin" >"$TMP/gds.out" 2>&1
	check "AESGLOBAL: the self-check runs the device check" 1 $?
	grep_out "AESGLOBAL: the self-check counts it" "$TMP/gds.out" "1 device cell(s)"

	# format 2 states no word order: the pairs are compared WORD by WORD,
	# the device cell is still not compared
	for n in m68k a64; do
		cp "$TMP/g-$n.bin" "$TMP/g2-$n.bin"
		poke "$TMP/g2-$n.bin" 4  '\000\002'
		poke "$TMP/g2-$n.bin" 20 '\000\000\000\000'
	done
	"$TOSDIFF" "$AESTSV" "$TMP/g2-m68k.bin" "$TMP/g2-a64.bin" >"$TMP/g2.out" 2>&1
	check "AESGLOBAL: format 2 pairs are compared WORD by WORD" 1 $?
	grep_out "AESGLOBAL: format 2 names the WORD" "$TMP/g2.out" \
	    "global\[3\] .*= 0x0000 (0) .*= 0x1143 (4419)"
	if grep -q "global\[3\.\.4\]\|global\[10\] .*= .*= " "$TMP/g2.out"; then
		echo "  FAIL format 2: a LONG was guessed or the planes were compared"
		fails=$((fails + 1))
	fi
else
	echo "  FAIL stub AES dump missing: $AESBIN / $AESTSV"
	fails=$((fails + 1))
fi

# --- the call area: retclass and capture (task T7) ---------------------
#
# The stub BIOS dump and its table come from test_runner_call earlier in the
# suite.  Record i of case table line i+2; a record is 320 bytes after the
# 32 byte header: ret at 36, capture at 40, ret_hi at 296, trap at 300.
#   0 Bconstat EXACT      1 Physbase PTR_RAM     2 Protobt IGNORE
#   3 Dsp_Available IGNORE  4 NVMaccess EXACT.W  5 EgetPalette IGNORE
#   6 Getrez EXACT.W      7 Drvmap NONZERO       8 VgetMonitor HANDLE.W
CALLBIN="$BUILD/stub-bios.bin"
CALLTSV="$BUILD/stub-bios.tsv"
cpatch() {   # cpatch <out> <record> <offset> <printf-bytes>  (from CALLBIN)
	[ -f "$1" ] || cp "$CALLBIN" "$1"
	printf "$4" | dd of="$1" bs=1 seek=$((32 + $2 * 320 + $3)) \
	    conv=notrunc status=none
}
if [ -f "$CALLBIN" ] && [ -f "$CALLTSV" ]; then
	"$TOSDIFF" --validate "$CALLBIN" "$CALLTSV" >"$TMP/cval.out" 2>&1
	check "validate accepts the BIOS dump against its table" 0 $?
	grep_out "validate names the BIOS area" "$TMP/cval.out" "area BIOS"
	grep_out "validate matches the table" "$TMP/cval.out" "matches stub-bios.tsv (9 cases)"

	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$CALLBIN" >"$TMP/csame.out" 2>&1
	check "identical BIOS dumps compare clean" 0 $?
	grep_out "the BIOS area is compared, not refused" "$TMP/csame.out" \
	    "0 of 9 cases differ"

	# EXACT: the low half differs
	rm -f "$TMP/c_ex.bin"; cpatch "$TMP/c_ex.bin" 0 36 '\000\000\000\000'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_ex.bin" >"$TMP/cex.out" 2>&1
	check "an EXACT return difference is reported" 1 $?
	grep_out "EXACT names the class" "$TMP/cex.out" "ret .*EXACT"
	grep_out "EXACT names the case" "$TMP/cex.out" "case 2 "
	grep_out "the comment is column five" "$TMP/cex.out" "Bconstat CON"
	grep_out "EXACT counts the case" "$TMP/cex.out" "1 of 9 cases differ"

	# EXACT at LONG width is the 64-bit register: -1 zero-extended differs
	rm -f "$TMP/c_zx.bin"; cpatch "$TMP/c_zx.bin" 0 296 '\000\000\000\000'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_zx.bin" >"$TMP/czx.out" 2>&1
	check "a LONG returned zero-extended is a difference" 1 $?
	grep_out "the 64-bit value is shown" "$TMP/czx.out" "0x00000000FFFFFFFF"

	# EXACT.W: only the WORD is the contract
	rm -f "$TMP/c_wh.bin"; cpatch "$TMP/c_wh.bin" 6 36 '\377\377'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_wh.bin" >"$TMP/cwh.out" 2>&1
	check "EXACT.W ignores d0 above the WORD" 0 $?
	rm -f "$TMP/c_wl.bin"; cpatch "$TMP/c_wl.bin" 6 38 '\022\064'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_wl.bin" >"$TMP/cwl.out" 2>&1
	check "EXACT.W compares the WORD" 1 $?
	grep_out "the WORD is shown" "$TMP/cwl.out" "0x1234"

	# IGNORE
	rm -f "$TMP/c_ig.bin"; cpatch "$TMP/c_ig.bin" 2 36 '\001\002\003\004'
	cpatch "$TMP/c_ig.bin" 2 296 '\005\006\007\010'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_ig.bin" >"$TMP/cig.out" 2>&1
	check "an IGNORE return is not compared" 0 $?

	# PTR_RAM, per side: odd, null, at the limit, above 4 GiB.  An even
	# address is fine: m68k structures are WORD aligned, and the oracle
	# itself returns such pointers (Iorec, Keytbl, Bconmap).
	rm -f "$TMP/c_pe.bin"; cpatch "$TMP/c_pe.bin" 1 36 '\000\253\315\002'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_pe.bin" >"$TMP/cpe.out" 2>&1
	check "PTR_RAM: an even, not 4-aligned pointer is fine" 0 $?
	rm -f "$TMP/c_pa.bin"; cpatch "$TMP/c_pa.bin" 1 36 '\000\253\315\001'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_pa.bin" >"$TMP/cpa.out" 2>&1
	check "PTR_RAM: an odd pointer is flagged" 1 $?
	grep_out "PTR_RAM names the side and the reason" "$TMP/cpa.out" \
	    "ret .*PTR_RAM c_pa.bin *= .*is odd"
	if grep -q "PTR_RAM stub-bios.bin" "$TMP/cpa.out"; then
		echo "  FAIL PTR_RAM flagged the side that is fine"
		fails=$((fails + 1))
	fi
	rm -f "$TMP/c_p0.bin"; cpatch "$TMP/c_p0.bin" 1 36 '\000\000\000\000'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_p0.bin" >"$TMP/cp0.out" 2>&1
	check "PTR_RAM: a null pointer is flagged" 1 $?
	grep_out "PTR_RAM null" "$TMP/cp0.out" "PTR_RAM c_p0.bin .*is null"
	rm -f "$TMP/c_pl.bin"; cpatch "$TMP/c_pl.bin" 1 36 '\200\000\000\000'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_pl.bin" >"$TMP/cpl.out" 2>&1
	check "PTR_RAM: 0x80000000 is flagged" 1 $?
	grep_out "PTR_RAM limit" "$TMP/cpl.out" "PTR_RAM c_pl.bin .*not < 0x80000000"
	rm -f "$TMP/c_ph.bin"; cpatch "$TMP/c_ph.bin" 1 296 '\000\000\000\001'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_ph.bin" >"$TMP/cph.out" 2>&1
	check "PTR_RAM: a pointer above 4 GiB is flagged" 1 $?
	grep_out "PTR_RAM high half" "$TMP/cph.out" \
	    "PTR_RAM c_ph.bin *= 0x0000000100ABCD00, not < 0x80000000"
	# the same violation on both sides: equal values, still a violation
	"$TOSDIFF" "$CALLTSV" "$TMP/c_pa.bin" "$TMP/c_pa.bin" >"$TMP/cpp.out" 2>&1
	check "PTR_RAM: a violation on both sides is still flagged" 1 $?
	if [ "$(grep -c "PTR_RAM c_pa.bin" "$TMP/cpp.out")" != 2 ]; then
		echo "  FAIL PTR_RAM must judge each side on its own"
		fails=$((fails + 1))
	fi
	grep_out "PTR_RAM counts the case" "$TMP/cpp.out" "1 of 9 cases differ"
	# the lower bound (TOOL11): below 0x400, EmuTOS's sysvars_start, lies
	# no structure the API points at -- a function number (Iorec's 0x0E)
	# or a small error code returned in place of a pointer is flagged
	rm -f "$TMP/c_pf.bin"; cpatch "$TMP/c_pf.bin" 1 36 '\000\000\000\016'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_pf.bin" >"$TMP/cpf.out" 2>&1
	check "PTR_RAM: a function number (0x0E) is flagged" 1 $?
	grep_out "PTR_RAM lower bound" "$TMP/cpf.out" \
	    "PTR_RAM c_pf.bin *= 0x000000000000000E, below 0x400"
	rm -f "$TMP/c_pb.bin"; cpatch "$TMP/c_pb.bin" 1 36 '\000\000\003\376'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_pb.bin" >"$TMP/cpb.out" 2>&1
	check "PTR_RAM: 0x3FE is flagged" 1 $?
	grep_out "PTR_RAM 0x3FE" "$TMP/cpb.out" "PTR_RAM c_pb.bin .*below 0x400"
	rm -f "$TMP/c_pc.bin"; cpatch "$TMP/c_pc.bin" 1 36 '\000\000\003\377'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_pc.bin" >"$TMP/cpc.out" 2>&1
	check "PTR_RAM: 0x3FF is flagged" 1 $?
	grep_out "PTR_RAM 0x3FF" "$TMP/cpc.out" "PTR_RAM c_pc.bin .*below 0x400"
	rm -f "$TMP/c_pd.bin"; cpatch "$TMP/c_pd.bin" 1 36 '\000\000\004\000'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_pd.bin" >"$TMP/cpd.out" 2>&1
	check "PTR_RAM: 0x400 is fine" 0 $?
	"$TOSDIFF" --selfcheck "$CALLTSV" "$TMP/c_pf.bin" >"$TMP/cpfs.out" 2>&1
	check "self-check: a function number as pointer is flagged" 1 $?
	grep_out "self-check names the lower bound" "$TMP/cpfs.out" \
	    "PTR_RAM c_pf.bin .*below 0x400"

	# --selfcheck: one dump alone, every relational rule on its own side
	"$TOSDIFF" --selfcheck "$CALLTSV" "$CALLBIN" >"$TMP/csc.out" 2>&1
	check "self-check: a clean dump passes" 0 $?
	grep_out "self-check names the verdict" "$TMP/csc.out" \
	    "passes every relational rule (9 cases)"
	"$TOSDIFF" --selfcheck "$CALLTSV" "$TMP/c_pa.bin" >"$TMP/csf.out" 2>&1
	check "self-check: a rule the dump fails is flagged" 1 $?
	grep_out "self-check routes a failure to the Researcher" "$TMP/csf.out" \
	    "route: Researcher), not a NewTOS finding"
	if [ "$(grep -c "PTR_RAM c_pa.bin" "$TMP/csf.out")" != 1 ]; then
		echo "  FAIL self-check must judge the one dump once"
		fails=$((fails + 1))
	fi
	"$TOSDIFF" --selfcheck "$CASES" "$CALLBIN" >"$TMP/csr.out" 2>&1
	check "self-check: a dump of another table is refused" 2 $?

	# NONZERO and HANDLE.W
	rm -f "$TMP/c_nz.bin"; cpatch "$TMP/c_nz.bin" 7 36 '\000\000\000\000'
	cpatch "$TMP/c_nz.bin" 7 296 '\000\000\000\000'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_nz.bin" >"$TMP/cnz.out" 2>&1
	check "NONZERO: zero is flagged" 1 $?
	grep_out "NONZERO names the reason" "$TMP/cnz.out" "NONZERO c_nz.bin .*is zero"
	rm -f "$TMP/c_hd.bin"; cpatch "$TMP/c_hd.bin" 8 38 '\377\376'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_hd.bin" >"$TMP/chd.out" 2>&1
	check "HANDLE.W: a negative WORD is flagged" 1 $?
	grep_out "HANDLE names the reason" "$TMP/chd.out" "HANDLE c_hd.bin .*is negative"
	rm -f "$TMP/c_hp.bin"; cpatch "$TMP/c_hp.bin" 8 36 '\177\377\000\001'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_hp.bin" >"$TMP/chp.out" 2>&1
	check "HANDLE: a different non-negative value is no difference" 0 $?

	# capture, trap and args are compared by value and named
	rm -f "$TMP/c_cp.bin"; cpatch "$TMP/c_cp.bin" 2 43 '\000'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_cp.bin" >"$TMP/ccp.out" 2>&1
	check "a capture difference is reported" 1 $?
	grep_out "the capture byte is named" "$TMP/ccp.out" "capture\[3\]"
	rm -f "$TMP/c_tr.bin"; cpatch "$TMP/c_tr.bin" 6 300 '\000\015'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_tr.bin" >"$TMP/ctr.out" 2>&1
	check "a trap difference is reported" 1 $?
	grep_out "the trap is named" "$TMP/ctr.out" "trap\[0\]"
	rm -f "$TMP/c_ar.bin"; cpatch "$TMP/c_ar.bin" 0 4 '\000\000\000\003'
	"$TOSDIFF" "$CALLTSV" "$CALLBIN" "$TMP/c_ar.bin" >"$TMP/car.out" 2>&1
	check "an argument difference is reported" 1 $?
	grep_out "the argument is named" "$TMP/car.out" "args\[0\]"
	if grep -q "ret_hi\|reserved" "$TMP/car.out"; then
		echo "  FAIL ret_hi or the reserved bytes were compared as a field"
		fails=$((fails + 1))
	fi
else
	echo "  FAIL stub BIOS dump missing: $CALLBIN / $CALLTSV"
	fails=$((fails + 1))
fi

# --- structures behind a pointer: layout captures (TOOL16) --------------
#
# The stub dump and its table come from test_runner_ptr.  A layout capture
# holds one 64-bit slot per field at capture + 8 * slot (record 40 + 8k).
# Its cases, record i: 0 Iorec(0) extiorec, 1 Iorec(1) iorec, 2 Bconstat,
# 3 Iorec(1) read back, 4 Iorec -> 0x0E, 5 Bconstat, 6 Iorec -> 0x7FFFFFF0,
# 7 four pointers (ptrs), 8 Super(0L), 9 Getmpb 0:mpb, 10 Super(token).
# Records 4, 6 and 7 fail rules on purpose (the stub's refused pointers),
# so even two identical dumps differ in exactly those three cases.
PTRBIN="$BUILD/stub-ptr.bin"
PTRTSV="$BUILD/stub-ptr.tsv"
ppatch() {   # ppatch <out> <record> <slot> <printf-bytes, 8>  (from PTRBIN)
	[ -f "$1" ] || cp "$PTRBIN" "$1"
	printf "$4" | dd of="$1" bs=1 seek=$((32 + $2 * 320 + 40 + $3 * 8)) \
	    conv=notrunc status=none
}
if [ -f "$PTRBIN" ] && [ -f "$PTRTSV" ]; then
	"$TOSDIFF" "$PTRTSV" "$PTRBIN" "$PTRBIN" >"$TMP/psame.out" 2>&1
	check "layout: identical dumps differ only in the refused pointers" 1 $?
	grep_out "layout: three cases" "$TMP/psame.out" "3 of 11 cases differ"
	grep_out "layout: a slot not read is named with its reason" \
	    "$TMP/psame.out" \
	    "iorec:ibuf *PTR_RAM stub-ptr.bin = not read, the pointer is below 0x400"
	grep_out "layout: the structure's end is checked" "$TMP/psame.out" \
	    "not read, the structure runs past 0x80000000"
	grep_out "layout: a followed pointer field is judged" "$TMP/psame.out" \
	    "ptrs:c *PTR_RAM stub-ptr.bin = 0x0000000000000401, is odd"
	grep_out "layout: what hangs from it is not read" "$TMP/psame.out" \
	    "ptrs:d->ibuf *PTR_RAM stub-ptr.bin = not read, the pointer is null"
	if grep -q "^case \(8\|9\|11\|12\|15\|18\|19\|20\) \|EXACT" "$TMP/psame.out"; then
		echo "  FAIL layout: a case that passes its rules was flagged"
		fails=$((fails + 1))
	fi

	# EXACT: a field value differs
	rm -f "$TMP/p_ex.bin"
	ppatch "$TMP/p_ex.bin" 1 1 '\000\000\000\000\000\000\000\200'
	"$TOSDIFF" "$PTRTSV" "$PTRBIN" "$TMP/p_ex.bin" >"$TMP/pex.out" 2>&1
	check "layout: an EXACT field difference is reported" 1 $?
	grep_out "layout: the field is named by layout and path" "$TMP/pex.out" \
	    "iorec:ibufsiz *EXACT *stub-ptr.bin *= 0x0000000000000100 *p_ex.bin *= 0x0000000000000080"
	grep_out "layout: the EXACT case counts" "$TMP/pex.out" "4 of 11 cases differ"

	# EXACT: one side not read
	rm -f "$TMP/p_nr.bin"
	ppatch "$TMP/p_nr.bin" 1 2 '\260\363\260\363\000\000\000\003'
	"$TOSDIFF" "$PTRTSV" "$PTRBIN" "$TMP/p_nr.bin" >"$TMP/pnr.out" 2>&1
	check "layout: a slot read on one side only differs" 1 $?
	grep_out "layout: the unread side says why" "$TMP/pnr.out" \
	    "iorec:ibufhd .*p_nr.bin *= not read (the pointer is below 0x400)"

	# PTR_RAM and NONZERO on a followed structure (the MD behind mp_free)
	rm -f "$TMP/p_md.bin"
	ppatch "$TMP/p_md.bin" 9 2 '\000\240\000\000\000\100\000\000'
	ppatch "$TMP/p_md.bin" 9 3 '\000\000\000\000\000\000\000\000'
	"$TOSDIFF" "$PTRTSV" "$PTRBIN" "$TMP/p_md.bin" >"$TMP/pmd.out" 2>&1
	check "layout: per-side classes on a followed structure" 1 $?
	grep_out "layout: PTR_RAM on a long field" "$TMP/pmd.out" \
	    "mpb:mp_free->md_start *PTR_RAM p_md.bin *= 0x00A0000000400000, not < 0x80000000"
	grep_out "layout: NONZERO" "$TMP/pmd.out" \
	    "mpb:mp_free->md_length *NONZERO p_md.bin *= 0x0000000000000000, is zero"
	if grep -q "PTR_RAM stub-ptr.bin.*md_start\|md_length *NONZERO stub-ptr" "$TMP/pmd.out"; then
		echo "  FAIL layout: a per-side class flagged the side that is fine"
		fails=$((fails + 1))
	fi

	# IGNORE: the EXT_IOREC's wr5 is reference, not contract
	rm -f "$TMP/p_ig.bin"
	ppatch "$TMP/p_ig.bin" 0 16 '\000\000\000\000\000\000\000\001'
	"$TOSDIFF" "$PTRTSV" "$PTRBIN" "$TMP/p_ig.bin" >"$TMP/pig.out" 2>&1
	grep_out "layout: an IGNORE field is not compared" "$TMP/pig.out" \
	    "3 of 11 cases differ"

	# the bytes after the last slot keep the poison and are compared
	rm -f "$TMP/p_tl.bin"
	ppatch "$TMP/p_tl.bin" 1 6 '\000'
	"$TOSDIFF" "$PTRTSV" "$PTRBIN" "$TMP/p_tl.bin" >"$TMP/ptl.out" 2>&1
	grep_out "layout: the capture after the slots is compared" "$TMP/ptl.out" \
	    "capture\[48\] .*after the layout's slots"

	# the self-check judges the per-side field classes too
	"$TOSDIFF" --selfcheck "$PTRTSV" "$TMP/p_md.bin" >"$TMP/psc.out" 2>&1
	check "layout: the self-check flags a field class" 1 $?
	grep_out "layout: self-check names the field" "$TMP/psc.out" \
	    "mpb:mp_free->md_length *NONZERO p_md.bin"
	if grep -q "EXACT" "$TMP/psc.out"; then
		echo "  FAIL layout: the self-check compared an EXACT field"
		fails=$((fails + 1))
	fi
else
	echo "  FAIL stub pointer dump missing: $PTRBIN / $PTRTSV"
	fails=$((fails + 1))
fi

# --- jar cases (TOOL18) --------------------------------------------------
#
# The stub dump and its table come from test_jar.  A jar case's value is
# ret_hi:ret (ret at 36, ret_hi at 296), all ones when the tag is absent;
# jar:* holds the tags at capture (40) + 4k.  Records:
#   0 jar:* EXACT            1 _CPU EXACT          2 _MCH EXACT
#   3 XHDI PTR_RAM           4 _FRB PTR_RAM (odd)  5 _FLK NONZERO (zero)
#   6 NTOS ABSENT            7 _SWI ABSENT (there) 8 EdDI NONZERO (absent)
#   9 Bconstat(2)            10 _MCH EXACT
# Records 4, 5, 7 and 8 fail their rule on purpose, so even two identical
# dumps differ in exactly those four cases.
JARBIN="$BUILD/stub-jar.bin"
JARTSV="$BUILD/stub-jar.tsv"
jpatch() {   # jpatch <out> <record> <offset> <printf-bytes>  (from JARBIN)
	[ -f "$1" ] || cp "$JARBIN" "$1"
	printf "$4" | dd of="$1" bs=1 seek=$((32 + $2 * 320 + $3)) \
	    conv=notrunc status=none
}
if [ -f "$JARBIN" ] && [ -f "$JARTSV" ]; then
	"$TOSDIFF" "$JARTSV" "$JARBIN" "$JARBIN" >"$TMP/jsame.out" 2>&1
	check "jar: identical dumps differ only in the refused cookies" 1 $?
	grep_out "jar: four cases" "$TMP/jsame.out" "4 of 11 cases differ"
	grep_out "jar: the case names its cookie" "$TMP/jsame.out" \
	    "^case 6  jar _FRB  _FRB, odd: refused"
	grep_out "jar: PTR_RAM on the value" "$TMP/jsame.out" \
	    "cookie *PTR_RAM stub-jar.bin = 0x00000401, is odd"
	grep_out "jar: NONZERO on the value" "$TMP/jsame.out" \
	    "cookie *NONZERO stub-jar.bin = 0x00000000, is zero"
	grep_out "jar: ABSENT, but present" "$TMP/jsame.out" \
	    "cookie *ABSENT stub-jar.bin = 0x000000BF, present"
	grep_out "jar: NONZERO, but absent" "$TMP/jsame.out" \
	    "cookie *NONZERO stub-jar.bin = not in the jar"
	if grep -q "^case \(2\|3\|4\|5\|8\|11\|12\) " "$TMP/jsame.out"; then
		echo "  FAIL jar: a case that passes its rule was flagged"
		fails=$((fails + 1))
	fi

	# EXACT: present on one side, absent on the other
	rm -f "$TMP/j_ab.bin"
	jpatch "$TMP/j_ab.bin" 2 36 '\377\377\377\377'
	jpatch "$TMP/j_ab.bin" 2 296 '\377\377\377\377'
	"$TOSDIFF" "$JARTSV" "$JARBIN" "$TMP/j_ab.bin" >"$TMP/jab.out" 2>&1
	check "jar: present against absent differs" 1 $?
	grep_out "jar: absent is named" "$TMP/jab.out" \
	    "cookie *EXACT *stub-jar.bin *= 0x00020000 *j_ab.bin *= absent"
	grep_out "jar: the EXACT case counts" "$TMP/jab.out" "5 of 11 cases differ"

	# EXACT: a value 0xFFFFFFFF (high half 0) is not absent
	rm -f "$TMP/j_ff.bin"
	jpatch "$TMP/j_ff.bin" 2 36 '\377\377\377\377'
	"$TOSDIFF" "$JARTSV" "$TMP/j_ab.bin" "$TMP/j_ff.bin" >"$TMP/jff.out" 2>&1
	check "jar: 0xFFFFFFFF against absent differs" 1 $?
	grep_out "jar: 0xFFFFFFFF is a value" "$TMP/jff.out" \
	    "j_ab.bin *= absent *j_ff.bin *= 0xFFFFFFFF"

	# jar:*: one tag differs -- both lists are printed as tags
	rm -f "$TMP/j_or.bin"
	jpatch "$TMP/j_or.bin" 0 40 'NTOS'
	"$TOSDIFF" "$JARTSV" "$JARBIN" "$TMP/j_or.bin" >"$TMP/jor.out" 2>&1
	check "jar: a different order differs" 1 $?
	grep_out "jar: the order of a" "$TMP/jor.out" \
	    "jar *EXACT *stub-jar.bin *= 6: _CPU _MCH _SWI XHDI _FRB _FLK"
	grep_out "jar: the order of b" "$TMP/jor.out" \
	    "j_or.bin *= 6: NTOS _MCH _SWI XHDI _FRB _FLK"
	if grep -q "capture\[" "$TMP/jor.out"; then
		echo "  FAIL jar: jar:*'s capture was compared byte-wise"
		fails=$((fails + 1))
	fi

	# jar:*: the count differs
	rm -f "$TMP/j_ct.bin"
	jpatch "$TMP/j_ct.bin" 0 36 '\000\000\000\005'
	"$TOSDIFF" "$JARTSV" "$JARBIN" "$TMP/j_ct.bin" >"$TMP/jct.out" 2>&1
	check "jar: a different count differs" 1 $?
	grep_out "jar: the count" "$TMP/jct.out" "j_ct.bin *= 5: _CPU"

	# the self-check judges the per-side classes, never EXACT
	"$TOSDIFF" --selfcheck "$JARTSV" "$TMP/j_or.bin" >"$TMP/jsc.out" 2>&1
	check "jar: the self-check flags the refused cookies" 1 $?
	grep_out "jar: self-check counts four" "$TMP/jsc.out" \
	    "the oracle fails a rule -- 4 case(s)"
	if grep -q "EXACT" "$TMP/jsc.out"; then
		echo "  FAIL jar: the self-check compared an EXACT cookie"
		fails=$((fails + 1))
	fi
else
	echo "  FAIL stub jar dump missing: $JARBIN / $JARTSV"
	fails=$((fails + 1))
fi

# --- peek cases (BIOS21) ------------------------------------------------
#
# The stub dump and its table come from test_peek.  A peek's value is
# ret_hi:ret (ret at 36, ret_hi at 296), zero-extended from its width; a
# MONOTONE peek holds its second read at capture (40).  Records:
#   0 $442:2 EXACT (20)         1 $484:1 EXACT (7)     2 $4F2:4 PTR_RAM
#   3 $4EE:2 EXACT (0xFFFF)     4 $5FC:4 MONOTONE (1000 then 1002)
#   5 $4BA:4 MONOTONE (stands)  6 $45E:4 NONZERO (zero) 7 Bconstat(2)
#   8 $5A8:4 EXACT              9 $420:4 IGNORE
# Records 5 and 6 fail their rule on purpose, so even two identical dumps
# differ in exactly those two cases.
PKBIN="$BUILD/stub-peek.bin"
PKTSV="$BUILD/stub-peek.tsv"
kpatch() {   # kpatch <out> <record> <offset> <printf-bytes>  (from PKBIN)
	[ -f "$1" ] || cp "$PKBIN" "$1"
	printf "$4" | dd of="$1" bs=1 seek=$((32 + $2 * 320 + $3)) \
	    conv=notrunc status=none
}
if [ -f "$PKBIN" ] && [ -f "$PKTSV" ]; then
	"$TOSDIFF" "$PKTSV" "$PKBIN" "$PKBIN" >"$TMP/ksame.out" 2>&1
	check "peek: identical dumps differ only in the refused cells" 1 $?
	grep_out "peek: two cases" "$TMP/ksame.out" "2 of 10 cases differ"
	grep_out "peek: the case names its cell" "$TMP/ksame.out" \
	    "^case 7  peek \$4BA:4  a counter that stands"
	grep_out "peek: MONOTONE, standing" "$TMP/ksame.out" \
	    "cell *MONOTONE stub-peek.bin = 0x00012345 then 0x00012345, did not advance"
	grep_out "peek: NONZERO on the cell" "$TMP/ksame.out" \
	    "ret *NONZERO stub-peek.bin = 0x0000000000000000, is zero"
	if grep -q "^case \(2\|3\|4\|5\|6\|9\|10\|11\) " "$TMP/ksame.out"; then
		echo "  FAIL peek: a case that passes its rule was flagged"
		fails=$((fails + 1))
	fi

	# EXACT: a WORD cell differs by value
	rm -f "$TMP/k_ex.bin"
	kpatch "$TMP/k_ex.bin" 0 36 '\000\000\000\025'
	"$TOSDIFF" "$PKTSV" "$PKBIN" "$TMP/k_ex.bin" >"$TMP/kex.out" 2>&1
	check "peek: a different cell differs" 1 $?
	grep_out "peek: the EXACT case counts" "$TMP/kex.out" "3 of 10 cases differ"
	grep_out "peek: the EXACT values" "$TMP/kex.out" \
	    "ret *EXACT *stub-peek.bin *= 0x0000000000000014 (20) *k_ex.bin *= 0x0000000000000015 (21)"

	# MONOTONE: another start and step on the other side is no difference,
	# and the second read is not compared byte-wise
	rm -f "$TMP/k_mo.bin"
	kpatch "$TMP/k_mo.bin" 4 36 '\000\001\000\000'
	kpatch "$TMP/k_mo.bin" 4 40 '\000\001\000\011'
	"$TOSDIFF" "$PKTSV" "$PKBIN" "$TMP/k_mo.bin" >"$TMP/kmo.out" 2>&1
	grep_out "peek: MONOTONE is judged per side" "$TMP/kmo.out" \
	    "2 of 10 cases differ"
	if grep -q "^case 6 \|capture\[" "$TMP/kmo.out"; then
		echo "  FAIL peek: a MONOTONE case was compared by value"
		fails=$((fails + 1))
	fi

	# MONOTONE: a counter that went back
	rm -f "$TMP/k_bk.bin"
	kpatch "$TMP/k_bk.bin" 4 40 '\000\000\003\347'
	"$TOSDIFF" "$PKTSV" "$PKBIN" "$TMP/k_bk.bin" >"$TMP/kbk.out" 2>&1
	check "peek: a counter that went back differs" 1 $?
	grep_out "peek: went back" "$TMP/kbk.out" \
	    "cell *MONOTONE k_bk.bin *= 0x000003E8 then 0x000003E7, went back"
	grep_out "peek: went back counts" "$TMP/kbk.out" "3 of 10 cases differ"

	# MONOTONE: a step across 2^32 is an advance
	rm -f "$TMP/k_wr.bin"
	kpatch "$TMP/k_wr.bin" 4 36 '\377\377\377\377'
	kpatch "$TMP/k_wr.bin" 4 40 '\000\000\000\001'
	"$TOSDIFF" "$PKTSV" "$PKBIN" "$TMP/k_wr.bin" >"$TMP/kwr.out" 2>&1
	grep_out "peek: a wrap is an advance" "$TMP/kwr.out" "2 of 10 cases differ"

	# the self-check judges the per-side classes, never EXACT
	"$TOSDIFF" --selfcheck "$PKTSV" "$TMP/k_ex.bin" >"$TMP/ksc.out" 2>&1
	check "peek: the self-check flags the refused cells" 1 $?
	grep_out "peek: self-check counts two" "$TMP/ksc.out" \
	    "the oracle fails a rule -- 2 case(s)"
	if grep -q "EXACT" "$TMP/ksc.out"; then
		echo "  FAIL peek: the self-check compared an EXACT cell"
		fails=$((fails + 1))
	fi
else
	echo "  FAIL stub peek dump missing: $PKBIN / $PKTSV"
	fails=$((fails + 1))
fi

# --- the profile check (TOOL19) ----------------------------------------
#
# A table that names u:0 or x: leaves the unit / the program extension to the
# run's profile (tosdump/profiles.tsv). The pinned oracle dumps of the two
# such tables, their LOGs beside them, are accepted; every way the LOG can
# fail to record the profile's value is refused, by --check-profile and
# before a comparison or a self-check. Header: pointer width at 20, word
# order at 22 (format 3).
REFS="$HERE/../reference"
TABLES="$HERE/../cases"
PU_TSV="$TABLES/bios-r2-phys.tsv"
PX_TSV="$TABLES/gemdos-mc-fs22.tsv"
PU_REF="$REFS/EMUTOS-1a7484ab-BIOS-r2-phys-disk"
PX_REF="$REFS/EMUTOS-1a7484ab-BIOS-mc-fs22-disk"
P="$TMP/profile"
mkdir -p "$P"
pcase() {   # pcase <dir> <ref-stem>: a copy of the dump and its LOG
	mkdir -p "$P/$1"
	cp "$2.BIN" "$P/$1/BIOS.BIN"
	cp "$2.LOG" "$P/$1/BIOS.LOG"
}
psig() {    # psig <bin> <ptr> <order>: forge the header's machine
	printf "\\000\\$(printf %o "$2")\\000\\$(printf %o "$3")" |
	    dd of="$1" bs=1 seek=20 conv=notrunc status=none
}
pedit() {   # pedit <log> <sed-expr>
	sed "$2" "$1" > "$1.new" && mv "$1.new" "$1"
}
if [ -f "$PU_REF.BIN" ] && [ -f "$PX_REF.BIN" ]; then
	# the oracle's own dumps, as pinned
	pcase ok "$PU_REF"
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/ok/BIOS.BIN" >"$TMP/p1.out" 2>&1
	check "profile: the oracle's u:0 dump is accepted" 0 $?
	grep_out "profile: names the row and the unit" "$TMP/p1.out" \
	    "hatari-oracle disk (tosdump/profiles.tsv), u:0 = unit 18, as its LOG BIOS.LOG records"
	pcase okx "$PX_REF"
	"$TOSDIFF" --check-profile "$PX_TSV" "$P/okx/BIOS.BIN" >"$TMP/p2.out" 2>&1
	check "profile: the oracle's x: dump is accepted" 0 $?
	grep_out "profile: names the extension" "$TMP/p2.out" "x: = .PRG"

	# the LOG missing
	pcase nolog "$PU_REF"; rm "$P/nolog/BIOS.LOG"
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/nolog/BIOS.BIN" >"$TMP/p3.out" 2>&1
	check "profile: a u:0 dump without its LOG is refused" 2 $?
	grep_out "profile: the missing LOG is named" "$TMP/p3.out" "its LOG BIOS.LOG is missing"

	# the unit line missing (DISKUNIT.TXT was not read)
	pcase nounit "$PU_REF"; pedit "$P/nounit/BIOS.LOG" '/^unit token/d'
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/nounit/BIOS.BIN" >"$TMP/p4.out" 2>&1
	check "profile: a LOG without the unit is refused" 2 $?
	grep_out "profile: no unit recorded" "$TMP/p4.out" "records no unit -- the run's profile named none"

	# a unit that is not the profile's
	pcase badunit "$PU_REF"; pedit "$P/badunit/BIOS.LOG" 's/physical unit 18/physical unit 26/'
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/badunit/BIOS.BIN" >"$TMP/p5.out" 2>&1
	check "profile: a unit that is not the profile's is refused" 2 $?
	grep_out "profile: both units are named" "$TMP/p5.out" \
	    "records unit 26 for u:0, the profile hatari-oracle disk (tosdump/profiles.tsv) names 18"

	# the LOG of another run (another table CRC)
	pcase crc "$PU_REF"; pedit "$P/crc/BIOS.LOG" 's/CRC 514944FD/CRC 514944FE/'
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/crc/BIOS.BIN" >"$TMP/p6.out" 2>&1
	check "profile: the LOG of another table is refused" 2 $?
	grep_out "profile: not this run" "$TMP/p6.out" "not the run of this dump"

	# the dump of the other machine: the row is the header's
	pcase le "$PU_REF"; psig "$P/le/BIOS.BIN" 8 2
	pedit "$P/le/BIOS.LOG" 's/^pointer 4 bytes, word order 1/pointer 8 bytes, word order 2/'
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/le/BIOS.BIN" >"$TMP/p7.out" 2>&1
	check "profile: an AArch64 dump recording 18 is refused" 2 $?
	grep_out "profile: the AArch64 row names 26" "$TMP/p7.out" \
	    "the profile xtask-tosdump disk (tosdump/profiles.tsv) names 26"
	pedit "$P/le/BIOS.LOG" 's/physical unit 18/physical unit 26/'
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/le/BIOS.BIN" >"$TMP/p8.out" 2>&1
	check "profile: an AArch64 dump recording 26 is accepted" 0 $?

	# a LOG whose machine is not the dump's
	pcase mach "$PU_REF"; psig "$P/mach/BIOS.BIN" 8 2
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/mach/BIOS.BIN" >"$TMP/p9.out" 2>&1
	check "profile: a LOG of another machine is refused" 2 $?
	grep_out "profile: the machine differs" "$TMP/p9.out" "says pointer 4 bytes, word order 1"

	# a machine without a row: no default
	pcase norow "$PU_REF"; psig "$P/norow/BIOS.BIN" 8 1
	pedit "$P/norow/BIOS.LOG" 's/^pointer 4 bytes, word order 1/pointer 8 bytes, word order 1/'
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/norow/BIOS.BIN" >"$TMP/p10.out" 2>&1
	check "profile: a machine without a profile row is refused" 2 $?
	grep_out "profile: no default" "$TMP/p10.out" "no default"

	# x: -- the line missing, an extension that is not the profile's
	pcase noext "$PX_REF"; pedit "$P/noext/BIOS.LOG" '/^program extension/d'
	"$TOSDIFF" --check-profile "$PX_TSV" "$P/noext/BIOS.BIN" >"$TMP/p11.out" 2>&1
	check "profile: a LOG without the extension is refused" 2 $?
	grep_out "profile: no extension recorded" "$TMP/p11.out" "records no program extension -- the run's profile named none"
	pcase badext "$PX_REF"; pedit "$P/badext/BIOS.LOG" 's/x:<path>\.PRG/x:<path>.NAP/'
	"$TOSDIFF" --check-profile "$PX_TSV" "$P/badext/BIOS.BIN" >"$TMP/p12.out" 2>&1
	check "profile: an extension that is not the profile's is refused" 2 $?
	grep_out "profile: both extensions are named" "$TMP/p12.out" \
	    "records extension \"NAP\" for x:, the profile hatari-oracle disk (tosdump/profiles.tsv) names PRG"

	# the comparison and the self-check refuse the same dumps
	"$TOSDIFF" "$PU_TSV" "$P/ok/BIOS.BIN" "$P/le/BIOS.BIN" >"$TMP/p13.out" 2>&1
	rc=$?
	if [ $rc -eq 2 ]; then
		echo "  FAIL profile: two dumps recording their own profiles' units were refused"
		sed 's/^/  | /' "$TMP/p13.out"
		fails=$((fails + 1))
	fi
	grep_out "profile: the comparison checks side b" "$TMP/p13.out" \
	    "xtask-tosdump disk (tosdump/profiles.tsv), u:0 = unit 26"
	"$TOSDIFF" "$PU_TSV" "$P/ok/BIOS.BIN" "$P/badunit/BIOS.BIN" >"$TMP/p14.out" 2>&1
	check "profile: a comparison with a wrong unit is refused" 2 $?
	"$TOSDIFF" "$PU_TSV" "$P/nolog/BIOS.BIN" "$P/ok/BIOS.BIN" >"$TMP/p15.out" 2>&1
	check "profile: a comparison without a LOG is refused" 2 $?
	"$TOSDIFF" --selfcheck "$PX_TSV" "$P/badext/BIOS.BIN" >"$TMP/p16.out" 2>&1
	check "profile: a self-check with a wrong extension is refused" 2 $?

	# the unit recorded twice
	pcase twice "$PU_REF"
	pedit "$P/twice/BIOS.LOG" '/^unit token/p'
	"$TOSDIFF" --check-profile "$PU_TSV" "$P/twice/BIOS.BIN" >"$TMP/p18.out" 2>&1
	check "profile: a LOG recording the unit twice is refused" 2 $?
	grep_out "profile: twice" "$TMP/p18.out" "records the unit more than once"

	# a table that leaves nothing to the profile needs no LOG
	if [ -f "$CALLBIN" ]; then
		"$TOSDIFF" --check-profile "$CALLTSV" "$CALLBIN" >"$TMP/p17.out" 2>&1
		check "profile: a table without u:0 and x: needs no LOG" 0 $?
		grep_out "profile: says so" "$TMP/p17.out" "leaves no value to the profile"
	fi
else
	echo "  FAIL pinned u:0 / x: references missing: $PU_REF / $PX_REF"
	fails=$((fails + 1))
fi

# --- the profile definition is read strictly (TOOL19) -------------------
# mkprofiles.awk compiles tosdump/profiles.tsv into tosdiff: a malformed row,
# a runner/profile pair twice or a machine twice ends the build.
MKP="$HERE/../host/mkprofiles.awk"
pdef() {   # pdef <name> <rows...>: a definition file
	f="$TMP/$1.tsv"; shift
	: > "$f"
	for r in "$@"; do printf '%s\n' "$r" >> "$f"; done
}
TAB=$(printf '\t')
pdef pgood "hatari-oracle${TAB}disk${TAB}4${TAB}1${TAB}18${TAB}PRG"
awk -f "$MKP" "$TMP/pgood.tsv" >"$TMP/pgood.h" 2>"$TMP/pgood.err"
check "profiles: a well-formed row is compiled" 0 $?
grep_out "profiles: the row is in the header" "$TMP/pgood.h" '{ "hatari-oracle", "disk", 4, 1, 18, "PRG" },'
for bad in "unit" "ext" "order" "fields"; do
	case $bad in
	unit)   row="r${TAB}p${TAB}4${TAB}1${TAB}40000${TAB}PRG" ;;
	ext)    row="r${TAB}p${TAB}4${TAB}1${TAB}18${TAB}prg" ;;
	order)  row="r${TAB}p${TAB}4${TAB}3${TAB}18${TAB}PRG" ;;
	fields) row="r${TAB}p${TAB}4${TAB}1${TAB}18" ;;
	esac
	pdef "pbad-$bad" "$row"
	awk -f "$MKP" "$TMP/pbad-$bad.tsv" >/dev/null 2>"$TMP/pbad-$bad.err"
	check "profiles: a row with a bad $bad is refused" 1 $?
done
pdef pdup "a${TAB}disk${TAB}4${TAB}1${TAB}18${TAB}PRG" "b${TAB}disk${TAB}4${TAB}1${TAB}26${TAB}NAP"
awk -f "$MKP" "$TMP/pdup.tsv" >/dev/null 2>"$TMP/pdup.err"
check "profiles: a machine named twice is refused" 1 $?
grep_out "profiles: names the machine" "$TMP/pdup.err" "pointer 4, word order 1 twice"
pdef pdup2 "a${TAB}disk${TAB}4${TAB}1${TAB}18${TAB}PRG" "a${TAB}disk${TAB}8${TAB}2${TAB}26${TAB}NAP"
awk -f "$MKP" "$TMP/pdup2.tsv" >/dev/null 2>"$TMP/pdup2.err"
check "profiles: a runner/profile pair twice is refused" 1 $?
pdef pnone "# only a comment"
awk -f "$MKP" "$TMP/pnone.tsv" >/dev/null 2>"$TMP/pnone.err"
check "profiles: an empty definition is refused" 1 $?

if [ "$fails" -eq 0 ]; then
	echo "  ok"
	exit 0
fi
echo "  $fails failure(s)"
exit 1
