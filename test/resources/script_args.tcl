# Run with: -- "two words" gold
assert {$argc == 2}
assert {[lindex $argv 0] eq "two words" && [lindex $argv 1] eq "gold"}
assert {[string match *script_args.tcl $argv0]}
clear [lindex $argv 1]
assert pixel 0 0 gold
