// The probabilities in the initial state only sum to 0.9.
dtmc

module main
	s : [0..2] init 0;

	[a] s=0 -> 0.45 : (s'=1) + 0.45 : (s'=2);
	[] s>0 -> 1 : (s'=s);
endmodule

rewards "a_steps"
	[a] true : 1;
endrewards
