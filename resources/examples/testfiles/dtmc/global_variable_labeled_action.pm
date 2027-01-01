// Only the second module has action b, which writes the global variable.
dtmc

global g : [0..1] init 0;

module first
	x : [0..1] init 0;

	[a] x=0 -> 1 : (x'=1);
endmodule

module second
	y : [0..1] init 0;

	[b] y=0 -> 0.5 : (y'=1) + 0.5 : (y'=1) & (g'=1);
endmodule
