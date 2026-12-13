// The transition reward of the transitions leaving s=0 must not be counted for instantaneous rewards, which only consider the state rewards.
dtmc

module m
    s : [0..2] init 0;

    [a] s=0 -> 0.5:(s'=1) + 0.5:(s'=2);
    [a] s=1 -> (s'=0);
    [] s=2 -> (s'=0);
endmodule

rewards "r"
    [a] s=0 -> true : 4;
    s=1 : 1;
endrewards
