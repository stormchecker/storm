// The sparse builder enumerates the initial states with an SMT solver.
// Storm's mod(x, 2) is 1 for x in {-3, -1, 1, 3}.
dtmc

module main
	x : [-3..3];

	[] x < 3 -> 1 : (x' = x + 1);
	[] x = 3 -> 1 : true;
endmodule

init
	mod(x, 2) = 1
endinit
