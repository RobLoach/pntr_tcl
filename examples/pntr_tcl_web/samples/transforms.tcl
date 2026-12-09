# Transforms: flip, rotate, scale and crop the whole image, printing its pixels after each.
proc show {title} {
    lassign [size] width height
    puts "$title, ${width}x$height:"
    for {set y 0} {$y < $height} {incr y} {
        set row ""
        for {set x 0} {$x < $width} {incr x} {
            set color [pixel $x $y]
            if {$color eq "#ffffffff"} {
                append row "#"
            } elseif {$color eq "#e62937ff"} {
                append row "r"
            } else {
                append row "."
            }
        }
        puts $row
    }
}

# A flag on a pole, with a red corner to follow.
size 8 6
clear black
fillrect 1 0 1 6 white
fillrect 2 0 4 3 white
pixel 0 0 red
show "drawn"

flip
assert pixel 7 0 red
show "flip"

flip vertical
assert pixel 7 5 red
show "flip vertical"

flip both
rotate 90
assert pixel 5 0 red
assert {[size] eq "6 8"}
show "rotate 90, clockwise"

crop 1 0 5 5
assert pixel 4 0 red
show "crop 1 0 5 5"

# Nearest neighbor keeps the pixels sharp, as 32x32 blocks.
scale 32
assert {[size] eq "160 160"}
assert pixel 159 0 red
assert pixel 128 31 red

# Smooth blends the edges as the image is tilted, growing the canvas to fit.
rotate 15 smooth
lassign [size] width height
assert {$width > 160 && $height > 160}
assert pixel 0 0 blank
puts "rotate 15 smooth, [size]"
puts [ascii 40]
