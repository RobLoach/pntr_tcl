# face.tcl: pntr_tcl --size=200x200 face.tcl
clear #87ceeb
fillcircle 100 105 70 #ffd93b
foreach x {75 125} {
    fillcircle $x 85 9 black
}
arc 100 105 38 25 155 black 3
text 76 12 black "Hello!"
assert pixel 100 105 #ffd93b
screenshot face.png
