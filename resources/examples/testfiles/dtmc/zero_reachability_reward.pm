dtmc

module chain
    s : [0..2] init 0;
    [] s=0 -> (s'=1);
    [] s=1 -> (s'=2);
    [] s=2 -> true;
endmodule

rewards
    s=1 : 1;
endrewards
