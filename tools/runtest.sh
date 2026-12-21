#!/bin/sh
# runtest.sh NAME CHECK INPUT host|nice|screen|rom|board|board-screen PROGRAM [ARGS...]
#
# Runs PROGRAM with INPUT as its console input, on the host, in
# niceemu ($NICEEMU, with --step-time, so that its clock counts steps),
# or on the board under its monitor (board, through tools/board.py,
# with the link in $BOARDLINK, such as "--eth 192.168.1.65"),
# and leaves its output in build/test/NAME.raw.
# screen is nice with --color, so that the screen at the halt, with
# its colors, is in the output too, and board-screen is board with it.
# rom runs PROGRAM, built for the monitor, at 0x40000 under the
# monitor's own ROM in niceemu ($NICEROM, NiceMonMEGA65's
# build/rom_test.bin), with the card image $SDCARD in slot 0, so INPUT
# starts it with "sys 0x40000" and ends with "halt", after a line that
# ends the program. The files of the card's folder NICE/CHESS are added
# to the output then, as mtools reads them: "card NAME SIZE", and each
# line of the file as "card> LINE". The size is of the file with the
# version as VERSION, as below, so that it does not depend on it.
# On the board the clock is real, so a timed search, its figures, and
# the move it finds, differ from the emulator's: board-screen leaves
# out of the comparison the rows that show the figures, and the moves,
# the FEN, the move list, and the board's squares, and it compares
# the row of pondering as "Ponder on" whether the engine ponders or not.
# The lines that match a pattern of tests/CHECK.grep (with the digits
# at the end of CHECK left out: perftsuite3 uses perftsuite.grep), after the
# prompts "> " and the times of info lines (" time N") are taken off, and
# then "exit N" with main's result,
# with the figures of the players' clocks on the screen as m:ss, and
# the version that follows "nice_chess " ($VERSION, which the Makefile
# exports) as VERSION, must be tests/CHECK.expected. Prints PASS or FAIL, and exits with 1
# on a failure.
set -u
name=$1 check=$2 input=$3 kind=$4 prog=$5
shift 5
dir=build/test
mkdir -p $dir
raw=$dir/$name.raw
out=$dir/$name.out
version="s/nice_chess ${VERSION:?the Makefile exports VERSION}/nice_chess VERSION/g"

if [ "$kind" = board ] || [ "$kind" = board-screen ]; then
    color=
    [ "$kind" = board-screen ] && color=--color
    python3 tools/board.py $BOARDLINK $color -i "$input" "$prog" < /dev/null > $raw
    r=$(grep -o '^Returned [0-9a-f]*' $raw | cut -c10-)
    if [ -n "$r" ]; then
        status=$(( 0x$r ))
    else
        status="none (the program did not return to the monitor)"
    fi
elif [ "$kind" = rom ]; then
    cat "${NICEROM:?the ROM}" "$prog" > $dir/$name.bin
    "$NICEEMU" --step-time --sd0 "${SDCARD:?the card image}" -i "$input" $dir/$name.bin < /dev/null > $raw
    r=$(grep -o '^Returned [0-9a-f]*' $raw | cut -c10-)
    if [ -n "$r" ]; then
        status=$(( 0x$r ))
    else
        status="none (the program did not return to the monitor)"
    fi
    mdir -b -i "$SDCARD" ::NICE/CHESS 2>/dev/null | sort | while IFS= read -r f; do
        echo "card ${f#::/NICE/CHESS/} $(mtype -i "$SDCARD" "$f" | sed "$version" | wc -c)"
        mtype -i "$SDCARD" "$f" | awk '{ print "card> " $0 }'
    done >> $raw
elif [ "$kind" = nice ] || [ "$kind" = screen ]; then
    color=
    [ "$kind" = screen ] && color=--color
    "$NICEEMU" --step-time $color -i "$input" "$prog" < /dev/null > $raw
    r1=$(grep -o 'R1  [0-9a-f]*' $raw | cut -c5-)
    if grep -q 'Halted (HALT)' $raw && [ -n "$r1" ]; then
        status=$(( 0x$r1 ))
    else
        status="none (the program did not halt)"
    fi
else
    "$prog" "$@" < "$input" > $raw
    status=$?
fi

expected=tests/$check.expected
clocks='/m\(White\|Black\)  /s/[0-9][0-9:]*:[0-9][0-9]/m:ss/'
{ sed 's/^\(> \)*//; s/ time [0-9][0-9]*//' $raw | grep -f tests/${check%%[0-9]*}.grep | sed "$clocks; $version"; echo "exit $status"; } > $out
if [ "$kind" = board-screen ]; then
    # The engine's moves come from timed searches too, so they and what
    # they decide are left out as well: the moves, the FEN, the move list,
    # and the board's squares, the segments whose background is not the
    # panel's (17;34;51, PANEL in src/ui/screen.c). The screen is read
    # before the input ends, when the engine may ponder (row 5 "Ponder
    # on: thinking on your time"); in niceemu the end of the input has
    # stopped it, so the row is compared as "Ponder on".
    p=$(printf '\001') e=$(printf '\033')
    squares="/^|/{s/$e\[48;2;17;34;51;/$p/g; s/$e\[48;2;[0-9;]*m[^$e$p]*//g; s/$p/$e[48;2;17;34;51;/g}"
    timed="/mDepth [0-9]*  Score /d; /m PV /d; /^move /d; /^fen /d; $squares; /m[0-9][0-9]*\. /d; s/Ponder on: thinking on your time/Ponder on/"
    expected=$dir/$name.expected
    sed "$timed" tests/$check.expected > $expected
    sed -i "$timed" $out
fi
if cmp -s $out $expected; then
    echo "PASS $name"
else
    echo "FAIL $name"
    diff $expected $out
    exit 1
fi
