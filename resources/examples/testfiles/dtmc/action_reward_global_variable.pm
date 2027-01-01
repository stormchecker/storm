// Action a does not write the global variable, but action b does. Both are enabled in the initial state.
dtmc

global g : [0..2] init 0;

module main
	x : [0..2] init 0;

	[a] x=0 -> 1 : (x'=1);
	[b] x=0 -> 1 : (x'=2) & (g'=2);
endmodule

rewards "a"
	[a] true : 1;
endrewards

rewards "b"
	[b] true : 1;
endrewards
