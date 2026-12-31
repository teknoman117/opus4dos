# OPUSDOS: a test bench for libopus's decoder

OPUSDOS decodes an Ogg Opus file into memory, times `opus_decode()` alone and prints a CRC of the
samples. It is for comparing decoders: stock libopus, and the ones tuned for a CPU, which are
branches of github.com/teknoman117/opus:

| Branch | Target |
|---|---|
| `386-dos` | 386SX/386EX: the fixed-point decoder, SILK above all |
| `486-dos` | 486DX: the float decoder on the x87 (on top of `386-dos`) |

## Building

A CMake project of its own, in this folder:

    cmake -S . -B build/dos -G Ninja --toolchain cmake/openwatcom-dos32a.cmake
    cmake --build build/dos                        # OPUSDOS.EXE, RSBENCH.EXE
    cmake -S . -B build/host -G Ninja && cmake --build build/host

| Setting | |
|---|---|
| `-DOPUS_DIR=` | the libopus checkout to build; by default `external/opus` |
| `-DX86_FLOAT=ON` | the float decoder; with `486-dos` its x87 routines too, unless `-DX86_X87_ASM=OFF`. Also builds FFTTEST, which checks the FFT against a DFT |
| `-DX86_DEFINES=` | `OPUS_NO_386_ASM`, `OPUS_NO_386_FIR`, `OPUS_386_ENTDEC` (`src/include/config/config.h`), as a list, for A/B builds |
| `-DX86_SILK_ONLY=ON` | leaves CELT out, for a board with 512 KB: its packets fail with `OPUS_UNIMPLEMENTED` |
| `-DX86_CPU_FLAG=-4r`, `-DX86_EXTRA_OPT=` | OpenWatcom's options |
| `-DOPUS4DOS_DIR=` | the OPUS4DOS checkout whose resampler RSBENCH times; by default this one |

## Running

    OPUSDOS file.opus [rate] [-s seconds] [-o out.wav] [-p] [-m] [-f]

`-p` times each packet, `-m` decodes to one channel, `-f` (float builds) converts to 16 bits
without libopus's soft clip.

| | |
|---|---|
| `scripts/run_dosbox.sh <EXE> "OPUSDOS SMB12.OPU 12000 -s 10"...` | in DOSBox, for the output, not the speed |
| `scripts/run386.py <86Box> <EXE> <command>...` | on an emulated 386SX-25 |
| `scripts/insncount.py <86Box> <EXE> dx2-66 <out.json> <file>...` | on an emulated 486, counting instructions; needs 86Box's branch `automation-insn-count` |
| `scripts/insnmodel.py`, `insnprof.py`, `prof386.py`, `prof_map.py` | clocks from the counts, and profiles by function |
| `scripts/compare.py <wav> <reference>` | SNR |
| `ts3100/hw_bench.py`, `hw_run.py` | on a real TS-3100, with `build/hw/<variant>.EXE` and `build/host/opusdos` |
| `ts3100/ts_run.py`, `ts_probe.py`, `ts_steptime.py` | on an emulated one |
| `generators/` | the scripts that wrote the 386 code |

86Box has to be built with `AUTOMATION=ON`. The test clips go in `media/`, which isn't in git.

## Checking a decoder

- Fixed point with the 386 multiplies: a DOS build has to give the host build's CRCs.
- With `OPUS_NO_386_ASM`, or stock libopus, that holds for SILK only: libopus's split multiplies
  for 32-bit CPUs are inexact, and the host's 64-bit ones aren't.
- Float: compare WAVs made with `-f` against a build with `-DX86_X87_ASM=OFF`: over 110 dB, and no
  sample off by more than 1. Without `-f`, the soft clip that `486-dos` leaves out looks like a
  large error.
