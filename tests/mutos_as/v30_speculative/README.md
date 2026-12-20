# 80186/V30 instructions of `-1` - test files without a golden

Seven MUTOS-assembly files covering every 80186/V30 instruction `mutos_as -1`
takes, paired by family as `tests/mutos_as/kernel_opt/mch_insw_outsw.s` pairs
`insw`/`outsw`:

| File                              | Instructions                                               |
|------------------------------------|-------------------------------------------------------------|
| `pusha_popa_test.s`                | `pusha` (0x60), `popa` (0x61)                                |
| `push_imm_test.s`                  | `push #imm16` (0x68), `push *imm8` (0x6A)                    |
| `insb_outsb_test.s`                | `insb` (0x6C), `outsb` (0x6E)                                 |
| `shift_rotate_imm_count_test.s`    | shift/rotate, immediate count != 1/CL (`C0`/`C1 /digit ib`)  |
| `enter_leave_test.s`               | `enter` (0xC8 iw ib), `leave` (0xC9)                          |
| `bound_test.s`                     | `bound reg,mem` (0x62 /r)                                     |
| `imul_imm_test.s`                  | `imul dst,imm` (2-op) and `imul dst,src,imm` (3-op), both 0x69/0x6B /r |

**No golden.** No MUTOS 1700 tool has these instructions - the original `as`
has none of them -, so these files are checked against independent tools
only. Do not name a file here `*.o.golden`, a suffix reserved for real
hardware output (`CLAUDE.md`, Workflow Guideline 2); reference bytes, should
they be added, are `*.o.crosschecked`.

## How they are checked

- `mutos_as -1 file.s` gives the objects recorded in `v30_with_1.md5`, and
  the report line of each (the 80186/V30 instructions by kind, on stderr;
  `docs/TOOLCHAIN_PLAN.md`, decision 16) is pinned in `v30_with_1.report`;
  `../check_switches.sh` (in `make test`) checks both, the refusals of `-1`
  (a byte constant `*n` of `push` or `imul` outside -128 to 127, a shift count
  outside 0 to 31) and a branch back over a shift by a constant (whose length
  pass 1 must know).
- Without `-1` the instruction words are words referring to undefined
  externals and the 80186 forms of `push`, `imul` and the shifts are refused,
  as in the original: `tests/realbin/ascmp.py goldens` runs these files
  through the original under the emulator and through `mutos_as` without
  `-1`, which treat them alike.
- Every instruction was decoded with `objdump -D -b binary -m i8086` and
  checked against the intended mnemonic, operands and addressing mode; the
  report's counts match `objdump`'s, opcode by opcode.
- `nasm_crosscheck.asm` re-encodes an instruction of each family with NASM
  (`nasm -O0 -f bin -l crosscheck.lst nasm_crosscheck.asm`, `CPU 186`,
  `BITS 16`); every case with one unambiguous encoding is byte for byte
  `mutos_as`'s. It cannot judge choices of the language itself, such as the
  marker `*` choosing the byte form `0x6B`, where NASM (even with `-O0`)
  takes the word form `0x69` for a value outside a signed byte - which is
  why `mutos_as` refuses such a value rather than encode its low byte.
- The relocations of `push_imm_test.o`: `#_localword` has an `R_DATA` entry,
  `#_externsym` an `R_EXT` entry with the right symbol number and bit 15 set,
  since its immediate word starts at an odd byte offset.

On the hardware the same encodings (not these files) ran in the kits of
`tests/rules/v30kit.py` and `v30time.py` on the owner's A7100 with its NEC
V30: `push` of a byte and of a word, `sal`/`sar`/`shr` of a register by 3 to
15, `imul ax,*n.`, `imul ax,#n` and the three-operand `imul` - every result
and every defined flag as the forms' definitions give them
(`docs/CPU_REFERENCE.md`). `pusha`/`popa`, `insb`/`outsb`, `enter`/`leave`,
`bound` and the rotates have not run on the hardware.

## Disassemblers

- `x86dis -L -e 16 -s intel -f file.o` silently stops at the first `ret`
  (0xC3) before the end of the segment - on `pusha_popa_test.o` it printed 4
  instructions (5 of 48 text bytes) without a warning. `x86dis -L -r 0 <len>
  -s intel` (an explicit range) decodes the whole buffer.
- `x86dis`'s 16-bit mode prints 32-bit register names for `rep movs`
  (`es:[edi], ds:[esi]`) even with `-L`; `objdump -m i8086` prints
  `%es:(%di),%ds:(%si)`. Use `objdump`.
