#!/bin/bash

aarch64-linux-gnu-gcc test_data.c -o firmware_data
aarch64-linux-gnu-gcc test_bss.c -o firmware_bss

ls -lhu ./

rm ./firmware_*
