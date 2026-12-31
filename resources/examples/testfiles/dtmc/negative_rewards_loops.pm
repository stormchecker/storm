// Every step before the target earns -1. Each of the first three states loops with probability 1/2.
dtmc

module m
    s : [0..3] init 0;

    [] s<3 -> 1/2 : (s'=s) + 1/2 : (s'=s+1);
    [] s=3 -> (s'=3);
endmodule

rewards "r"
    s<3 : -1;
endrewards

label "target" = s=3;
