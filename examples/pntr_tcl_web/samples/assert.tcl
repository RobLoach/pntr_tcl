# Assert: check the image as it's drawn. Change a color below to see one fail.
clear black
fillrect 0 0 128 256 red
fillrect 128 0 128 256 blue

assert pixel 10 10 red
assert pixel 200 10 blue
assert {[size] eq "256 256"} "the image is 256x256"

# A pixel's color, like #e62937ff, which is pntr's red.
puts "The left is [pixel 10 10]"

# A tolerance allows each channel to be a little off.
pixel 64 64 #e8293a
assert pixel 64 64 red 4
puts "All good!"
