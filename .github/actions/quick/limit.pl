# limit.pl <seconds> <command ...>: the command, stopped with all it started when the time is up (macOS has no `timeout`)
use strict; use warnings;
my $s = shift; my $pid = fork();
die "fork: $!" unless defined $pid;
if (!$pid) { setpgrp(0, 0); exec @ARGV or exit 127 }
$SIG{ALRM} = sub { print STDERR "stopped after $s seconds: @ARGV\n"; kill 'TERM', -$pid; sleep 3; kill 'KILL', -$pid; exit 124 };
alarm $s; waitpid($pid, 0); exit($? >> 8 || ($? ? 1 : 0));
