#!/usr/bin/env bash
#
# run_goldens.sh - assembles every *.s file in the current directory
# with mutos_as, then diffs the result against its <name>.o.golden
# reference, and prints a three-way summary at the end:
#
#   1. Clean assemblies (mutos_as succeeded AND the diff matched)
#   2. Assemblies where mutos_as succeeded but the diff found a mismatch
#   3. Assemblies where mutos_as itself reported an error
#
# Usage:
#   ./run_goldens.sh                # uses "mutos_as" from $PATH
#   MUTOS_AS=../build/mutos_as ./run_goldens.sh   # use a specific binary
#
# Exit status: 0 if every file fell into category 1 (or had no golden
# to compare against), 1 if any file fell into category 2 or 3.
#
# Options: a source needs one only if it uses 80186 instructions, which
# mutos_as assembles with -1 only (the original as has none: it takes
# insw, pusha, ... for an undefined symbol; docs/MUTOS_ORIGINAL_BUGS.md,
# AS-02). The sources and goldens are never touched, so the option is
# named here, by file.

set -u

# The goldens are the original's output: the tools run in the original
# mode, whatever their default (src/h/mutos_mode.h; docs/TOOLCHAIN_PLAN.md,
# decision 13). A switch on a command line below still counts.
MUTOS_MODE=original
export MUTOS_MODE

MUTOS_AS="${MUTOS_AS:-mutos_as}"

if ! command -v "$MUTOS_AS" >/dev/null 2>&1; then
    echo "error: '$MUTOS_AS' not found (set \$MUTOS_AS or add it to \$PATH)" >&2
    exit 1
fi

# Arrays collecting the .s filename for each outcome category.
ok=()
diff_fail=()
asm_fail=()
no_golden=()

# Captured mutos_as/diff output per file, keyed by filename, for the
# short diagnostic shown under each failing entry in the summary.
declare -A asm_fail_msg
declare -A diff_fail_msg

tmp_out="$(mktemp)"
trap 'rm -f "$tmp_out"' EXIT

# The extra options of one source (none for almost all).
extra_opts() {
    case "$1" in
        mch_insw_outsw) echo "-1" ;;   # mch.s with insw/outsw as mnemonics
        *) ;;
    esac
}

shopt -s nullglob
for src in *.s; do
    base="${src%.s}"
    obj="${base}.o"
    golden="${base}.o.golden"
    opts="$(extra_opts "$base")"

    # shellcheck disable=SC2086
    if ! "$MUTOS_AS" $opts "$src" -o "$obj" >"$tmp_out" 2>&1; then
        asm_fail+=("$src")
        asm_fail_msg["$src"]="$(tail -n 1 "$tmp_out")"
        continue
    fi

    if [ ! -f "$golden" ]; then
        no_golden+=("$src")
        continue
    fi

    if diff -q "$obj" "$golden" >"$tmp_out" 2>&1; then
        ok+=("$src")
    else
        diff_fail+=("$src")
        diff_fail_msg["$src"]="$(tail -n 1 "$tmp_out")"
    fi
done

echo "=============================================="
printf '1. Error free assembler runs (%d)\n' "${#ok[@]}"
if [ "${#ok[@]}" -eq 0 ]; then
    printf '  (none)\n'
else
    for f in "${ok[@]}"; do printf '  %s\n' "$f"; done
fi

echo ""
printf '2. Assembler runs with errors running diff (%d)\n' "${#diff_fail[@]}"
if [ "${#diff_fail[@]}" -eq 0 ]; then
    printf '  (none)\n'
else
    for f in "${diff_fail[@]}"; do
        printf '  %s\n      -> %s\n' "$f" "${diff_fail_msg[$f]}"
    done
fi

echo ""
printf '3. Assembler runs with errors calling %s (%d)\n' "$MUTOS_AS" "${#asm_fail[@]}"
if [ "${#asm_fail[@]}" -eq 0 ]; then
    printf '  (none)\n'
else
    for f in "${asm_fail[@]}"; do
        printf '  %s\n      -> %s\n' "$f" "${asm_fail_msg[$f]}"
    done
fi

if [ "${#no_golden[@]}" -gt 0 ]; then
    echo ""
    printf 'Note: No *.o.golden file found, so not compared (%d)\n' "${#no_golden[@]}"
    for f in "${no_golden[@]}"; do printf '  %s\n' "$f"; done
fi
echo "=============================================="

[ "${#diff_fail[@]}" -eq 0 ] && [ "${#asm_fail[@]}" -eq 0 ]
