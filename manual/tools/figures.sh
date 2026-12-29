#!/bin/sh
# figures.sh PCB - the book's board drawings (manual/figures), from the board's layout file (revision 2.0A)
PCB=${1:-../board/hydra-16.kicad_pcb}
D=$(dirname "$0")/..
B="node $D/tools/board.js"
$B "$PCB" "$D/figures/board-tour.svg" --key --names all \
 --color 'Processor:#e23d28:U1' --color 'Memory (RAM):#2a62b8:U7,U25,U27,J1,J2,J6,J7' --color 'ROM:#3fa046:U6,U30-U37' \
 --color 'Registers and mirrors:#f2c12e:U12-U17,U39,U40,U46,U28,J8' --color 'Input/output:#f08a24:U2,U3,U5,J3,J18-J25,J27,J28' \
 --color 'Sound:#9b59b6:U38,U41,U42,IC1,J26' --color 'Slots:#999999:J12-J17' \
 --color 'Power and clock:#6b4f2a:J11,J10,U43,F1-F3,Y1,Y2,U29,J5' --color 'Time chip:#d6449a:U22,Y3,BT1'
# The building steps: the step's parts coloured, the rest faded (as joints.js counts them)
step() { n=$1; shift; $B "$PCB" "$D/figures/build-$n.svg" --fade --names colored "$@"; }
step 1 --color 'Resistors:#e23d28:R1-R31' --color 'Resistor networks:#f08a24:RN1-RN5'
step 2 --color 'Ceramic capacitors:#f2c12e:C1-C16,C23-C50,C52,C57,C58,C60-C64,C66-C71,C73,C74,C76-C78,C81-C94,C96,C98-C101'
step 3 --color 'Chip sockets:#3fa046:U1-U42,U44-U47,IC1,J28'
step 4 --color 'Oscillators, crystal and reset chip:#9b59b6:Y1-Y3,U43' --color 'Pin headers:#2a62b8:J4,J5,J8-J10,J27' \
 --color 'Pin sockets:#f08a24:J18-J25'
step 5 --color 'Electrolytic capacitors:#e23d28:C17-C22,C51,C53-C56,C59,C65,C72,C75,C79,C80,C95,C97' --color 'Fuses:#2a62b8:F1-F3'
step 6 --color 'Connectors:#6b4f2a:J3,J11,J12-J17,J26' --color 'Memory slots:#2a62b8:J1,J2,J6,J7' \
 --color 'Battery holder:#e23d28:BT1'
# The memory card (bought assembled), front and back
$B "$(dirname "$PCB")/MemoryModuleCard/MemoryModuleCard.kicad_pcb" "$D/figures/memmodule.svg" --both --key --names all \
 --color 'RAM chips:#3fa046:U1-U4' --color 'Resistors:#e23d28:R1-R8' --color 'Capacitors:#f2c12e:C1-C22' \
 --color 'Gold fingers:#2a62b8:J1'
# The Vera X carrier card (Chapter 7): its steps, and where the module sits
V=$(dirname "$PCB")/2.0A/HydraVeraXCard/HydraVeraXCard.kicad_pcb
card() { n=$1; shift; $B "$V" "$D/figures/card-$n.svg" --pins J2 --fade --key --names colored "$@"; }
card 1 --color 'Step 1, resistors:#e23d28:R1-R7' --color 'Step 2, diodes:#2a62b8:D1-D3'
card 2 --color 'Resistor network:#f08a24:RN1' --color 'Chip sockets:#3fa046:U1-U3'
card 3 --color 'Step 4, ceramic capacitors:#f2c12e:C2-C7,C11' --color 'Step 5, LEDs:#9b59b6:D8,D9' \
 --color 'Step 5, pin headers:#2a62b8:J5,J6,JP1-JP4'
card 4 --color 'Step 6, header J2:#2a62b8:J2' --color 'Step 6, polarized:#e23d28:C1,C10' --color 'Step 6, either way:#f2c12e:C8,C9,F1' \
 --color 'Step 7, PS/2 sockets:#6b4f2a:J3,J4'
$B "$V" "$D/figures/card-top.svg" --pins J2 --fade --names colored --color 'J2:#2a62b8:J2' --color 'PS/2 sockets:#6b4f2a:J3,J4' \
 --area '114.6,47.8,169.6,144:#b8321f:The VERA X module, 19 mm|above the card. Its SD card|slot is at the top edge, and|its VGA socket at the right.'
# 1.8D's memory daughter cards (their layout files beside the main board's)
M=$(dirname "$PCB")/MemoryDaughterCard
$B "$M/MemDaughterCard.kicad_pcb" "$D/figures/memcard.svg" --key --names all \
 --color 'Connectors to the main board:#2a62b8:J1,J2' --color 'Module jumper:#e23d28:J3' --color 'RAM sockets:#3fa046:IC1-IC4'
$B "$M/MemDaughterCard_SurfaceMount.kicad_pcb" "$D/figures/memsmd.svg" --key --names all \
 --color 'Connectors to the main board:#2a62b8:J1,J2' --color 'Module jumpers:#e23d28:J3,J4' --color 'RAM chips:#3fa046:IC1-IC8'
# Appendix I: every part, by kind
$B "$PCB" "$D/figures/board-parts.svg" --key --names all \
 --color 'Chips (in sockets):#3fa046:U1-U42,U44-U47,IC1,J28' \
 --color 'Resistors and networks:#e23d28:R*,RN*' --color 'Capacitors:#f2c12e:C*' \
 --color 'Connectors, slots and headers:#f08a24:J1-J28' --color 'Oscillators, crystal and reset chip:#9b59b6:Y1-Y3,U43' \
 --color 'Fuses and battery holder:#6b4f2a:F1-F3,BT1'
# The cover: every part coloured by what it does, no names
$B "$PCB" "$D/figures/cover.svg" --names none \
 --color 'Processor:#e23d28:U1' --color 'Memory (RAM):#2a62b8:U7,U25,U27,J1,J2,J6,J7' --color 'ROM:#3fa046:U6,U30-U37' \
 --color 'Registers and mirrors:#f2c12e:U12-U17,U39,U40,U46,U28,J8' --color 'Input/output:#f08a24:U2,U3,U5,J3,J18-J25,J27,J28' \
 --color 'Sound:#9b59b6:U38,U41,U42,IC1,J26' --color 'Slots:#999999:J12-J17' \
 --color 'Power and clock:#6b4f2a:J11,J10,U43,F1-F3,Y1,Y2,U29,J5' --color 'Time chip:#d6449a:U22,Y3,BT1' \
 --color 'Logic:#7fb8a4:U4,U8-U11,U18-U21,U23,U24,U26,U44,U45,U47' \
 --color 'Resistors:#d98c8c:R*,RN*' --color 'Capacitors:#e8d27a:C*'
