zig build-exe -O ReleaseFast -fstrip snowfall.zig


perf stat -r 1 -e cycles,instructions,branches,branch-misses,cache-references,cache-misses,LLC-loads,LLC-load-misses,L1-dcache-loads,L1-dcache-load-misses,dTLB-load-misses,dTLB-store-misses,iTLB-load-misses   -- ./snowfall -s '*' -c 200 -g 2 -p -s '#' -c 100 -g 3 -f 12


ZIG:

 Performance counter stats for './snowfall -s * -c 200 -g 2 -p -s # -c 100 -g 3 -f 12':

       456 864 570      cycles:u                                                                (61,53%)
       840 059 260      instructions:u                                                          (69,23%)
       117 822 485      branches:u                                                              (68,79%)
         1 262 721      branch-misses:u                                                         (69,10%)
        38 980 914      cache-references:u                                                      (68,76%)
           183 085      cache-misses:u                                                          (69,14%)
         1 375 691      LLC-loads:u                                                             (69,57%)
             2 529      LLC-load-misses:u                                                       (69,51%)
       130 998 524      L1-dcache-loads:u                                                       (69,68%)
        26 957 207      L1-dcache-load-misses:u                                                 (69,34%)
            23 708      dTLB-load-misses:u                                                      (61,64%)
            10 161      dTLB-store-misses:u                                                     (61,39%)
            26 587      iTLB-load-misses:u                                                      (61,55%)

      15,023786559 seconds time elapsed

       0,165588000 seconds user
       3,699602000 seconds sys


       
       
       
C++:

 Performance counter stats for './snowfall -p -s * -c 200 -g 2 -p -s # -c 100 -g 3 -f 12':

       604 511 275      cycles:u                                                                (61,18%)
     1 340 899 197      instructions:u                                                          (69,23%)
       218 928 946      branches:u                                                              (68,67%)
         1 117 250      branch-misses:u                                                         (68,87%)
        32 525 428      cache-references:u                                                      (68,89%)
           231 577      cache-misses:u                                                          (69,53%)
         1 463 915      LLC-loads:u                                                             (69,49%)
             9 304      LLC-load-misses:u                                                       (69,95%)
       434 364 108      L1-dcache-loads:u                                                       (69,31%)
        25 728 418      L1-dcache-load-misses:u                                                 (69,29%)
            30 155      dTLB-load-misses:u                                                      (61,83%)
             6 689      dTLB-store-misses:u                                                     (61,18%)
            50 387      iTLB-load-misses:u                                                      (61,80%)

      15,013489510 seconds time elapsed

       0,174902000 seconds user
       3,692667000 seconds sys
