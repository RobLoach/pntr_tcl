# Procs and loops: a checkerboard and rings, drawn by procs.
proc checkerboard {cells a b} {
    lassign [size] width height
    set w [expr {$width / $cells}]
    set h [expr {$height / $cells}]
    for {set y 0} {$y < $cells} {incr y} {
        for {set x 0} {$x < $cells} {incr x} {
            set color [expr {($x + $y) % 2 ? $a : $b}]
            fillrect [expr {$x * $w}] [expr {$y * $h}] $w $h $color
        }
    }
}

proc rings {x y count colors} {
    for {set i $count} {$i > 0} {incr i -1} {
        set color [lindex $colors [expr {$i % [llength $colors]}]]
        fillcircle $x $y [expr {$i * 10}] $color
    }
}

checkerboard 8 #222222 #444444
rings 128 128 10 {red orange yellow green blue purple}
puts "Drew [expr {8 * 8}] squares and 10 rings"
