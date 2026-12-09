# Gradient: blend between four corner colors, then lay a fading row of bars over it.
lassign [size] width height
gradient 0 0 $width $height red yellow blue green
for {set i 0} {$i < 8} {incr i} {
    set alpha [format %02x [expr {255 - $i * 30}]]
    fillrect [expr {16 + $i * 28}] [expr {$height - 48}] 24 32 "#ffffff$alpha"
}
