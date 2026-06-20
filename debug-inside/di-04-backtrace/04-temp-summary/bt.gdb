target remote :1234
c
set logging overwrite on
set logging file /tmp/bt.txt
set logging on
x/64gx $sp
set logging off
quit
