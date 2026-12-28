# Text and fonts: the default font, then the Tuffy TTF font at a few sizes.
clear #1e1e2e
text 10 10 white "The default font"
set y 30
foreach size {16 24 32 48} {
    font tuffy.ttf $size
    text 10 $y #f5c2e7 "Tuffy $size"
    incr y [expr {$size + 8}]
}

# -align center puts the middle of the text at x, and textsize says how big it is.
font tuffy.ttf 20
set message "Centered!"
lassign [textsize $message] w h
lassign [size] width height
fillrect 0 [expr {$height - $h - 16}] $width [expr {$h + 16}] #89b4fa
text [expr {$width / 2}] [expr {$height - $h - 8}] #1e1e2e $message -align center
font default
