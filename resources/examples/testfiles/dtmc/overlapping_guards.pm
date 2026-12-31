// Two commands are enabled in the initial state. In a DTMC, each of them is taken with probability 1/2.
dtmc

module main
	s : [0..2] init 0;

	[] s=0 -> 0.5 : (s'=1) + 0.5 : (s'=2);
	[] s=0 -> 1 : (s'=1);
	[] s>0 -> 1 : (s'=s);
endmodule
