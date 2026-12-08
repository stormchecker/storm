// Transition rewards whose target predicate refers to the successor state.
dtmc

module m
    s : [0..2] init 0;
    [a] s=0 -> 0.5:(s'=1) + 0.5:(s'=2);
    [b] s>0 -> (s'=s);
endmodule

rewards "r"
    [a] s=0 -> s=1 : 4;
    [a] s=0 -> s=2 : 1;
endrewards
