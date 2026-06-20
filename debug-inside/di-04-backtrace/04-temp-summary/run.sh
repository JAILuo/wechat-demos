#!/bin/bash
set -e  # 遇错即停

echo "=== Compile ==="
aarch64-linux-gnu-gcc -O0 -g -fno-omit-frame-pointer -no-pie -o vuln vuln.c

echo "=== Kill old QEMU (if any) ==="
pkill -f "qemu-aarch64.*-g 1234" || true
sleep 1

echo "=== Start QEMU ==="
qemu-aarch64 -L /usr/aarch64-linux-gnu/ -g 1234 ./vuln &
QEMU_PID=$!

echo "=== Run GDB script ==="
gdb-multiarch -q -x bt.gdb ./vuln

echo "=== Parse result ==="
./bt.sh

echo "=== Done (QEMU PID $QEMU_PID) ==="
rm ./vuln
