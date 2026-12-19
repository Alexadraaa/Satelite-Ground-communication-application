# PUS Test Service application: how to run it

The application plays the satellite. It reads telecommands (TC) as raw hexadecimal, one per line, and prints the telemetry (TM) packets that answer them (ECSS-E-70-41A, Service 17 and Service 1 subtypes (1,1), (1,2), (1,7)).

Needs `g++` with C++17 support (tested with g++ 11.4 on Ubuntu 22.04). Run every command from the project folder.

## Build

```bash
g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -I. crc.cpp tc_parser.cpp tm_builder.cpp hex_io.cpp engine.cpp main.cpp -o satellite
```

## Run

From a file:

```bash
./satellite tests/01_exercise_example.txt
```

From the keyboard: start it with no file name, paste or type one TC per line, and press Ctrl+D to finish.

```bash
./satellite
18 00 C0 01 00 05 19 11 01 00 DE AD
```

Output for that TC, one line per TM with a description after it:

```
[08 00 C0 01 00 09 10 01 01 00 18 00 C0 01 DE AD]     - Acc Success TM_1_1 emitted
[08 00 C0 02 00 05 10 11 02 00 DE AD]                 - Tm "Link Connection Report" TM_17_2 emitted
[08 00 C0 03 00 09 10 01 07 00 18 00 C0 01 DE AD]     - Exe Success TM_1_7 emitted
```

Input rules:

- One TC per line, as pairs of hexadecimal digits `0-9` and `A-F` (uppercase), separated by spaces or tabs.
- Blank lines are skipped. Windows line endings are accepted.
- A line that is not valid hexadecimal, or a TC that is wrong in any way, is answered with one TM(1,2) that names the cause.
- If a file name is given but cannot be opened, the program says so and ends with exit status 1.

## Tests

All nine test files at once. Each `tests/NAME.txt` is an input and `tests/NAME.expected` is the output it must produce:

```bash
bash run_tests.sh
```

One test file: print the output, then compare it with the expected output (no output from `diff` means they are identical). Replace the name to run another one.

```bash
./satellite tests/03_every_failure_cause.txt
./satellite tests/03_every_failure_cause.txt | diff - tests/03_every_failure_cause.expected
```

The test names are `01_exercise_example`, `02_ack_all_16_values`, `03_every_failure_cause`, `04_multiple_faults_order`, `05_header_fields`, `06_ack_start_progress_ignored`, `07_mixed_session`, `08_counter_wraps_at_16384` and `09_formatting_crlf_bom_blanks`. The file `tests/README` says what each one checks.

## Individual progress tests

One small program for each part below `main`. Build and run each on its own; the checksum printed must equal the one shown. Leave out `| md5sum` to read the individual cases.

| Part | Command | Expected checksum |
| --- | --- | --- |
| TC parser | `g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -I. crc.cpp tc_parser.cpp individual_progress_tests/try_parser.cpp -o try_parser && ./try_parser \| md5sum` | `220ad2eee585e8c97dc4c6af89c3ab22` |
| TM builder | `g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -I. crc.cpp tm_builder.cpp individual_progress_tests/try_builder.cpp -o try_builder && ./try_builder \| md5sum` | `5a52dcfeae7ca7a3972d7db314165d1b` |
| Hexadecimal conversion | `g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -I. hex_io.cpp individual_progress_tests/try_hex.cpp -o try_hex && ./try_hex \| md5sum` | `5fe041a303e40a1fb6ab40c963030ed9` |
| Engine | `g++ -std=c++17 -Wall -Wextra -Wpedantic -Werror -I. crc.cpp tc_parser.cpp tm_builder.cpp hex_io.cpp engine.cpp individual_progress_tests/try_engine.cpp -o try_engine && ./try_engine \| md5sum` | `0eb9d6a361c3c8c6d3228ca7c3b3141c` |
