dtmc

module main
	s : [0..5] init 0;

	[] s=0 -> 1/2 : (s'=5) + 1/2 : (s'=4);
	[] s=4 -> (s'=5);
	[] s=5 -> true;

endmodule

label "goal" = s=5;
label "condition" = s=4;
