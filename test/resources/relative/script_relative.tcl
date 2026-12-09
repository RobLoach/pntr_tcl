# Used by pntr_tcl_test.c. The files it uses are relative to this one.
size 64 48
clear black
image ../font.png 0 0
font ../tuffy.ttf 12
text 0 20 white Hi
font ../font.png { abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.,!?-+/}
text 0 32 white Hi
screenshot script_relative.png
assert image script_relative.png
pixel 0 0 red
assert {[catch {assert image script_relative.png 0 script_relative_diff.png}]}
