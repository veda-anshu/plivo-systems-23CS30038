# RUNLOG

| Profile | Delay (ms) | Miss % | Overhead | Changes / Notes |
|---------|------------|--------|----------|-----------------|
| A       | 60         | 2.27%  | 1.02x    | Baseline. Fails because dropped packets are never recovered. |
| A       | 100        | 0.87%  | 1.24x    | Implemented basic FEC (N=5) and Jitter Buffer. |
| B       | 98         | 0.80%  | 1.98x    | **Switched to Timed Fractional Duplication.** Delay duplicated packets by 12ms. |
| A       | 55         | 0.73%  | 1.98x    | Tested Profile A with Fractional Duplication. |
| B       | 73         | 0.87%  | 2.00x    | **Switched to Reed-Solomon Erasure Coding.** Massive improvement! |
| B       | 72         | 0.93%  | 2.00x    | Tested Profile B at 72ms. Barely valid! |
| A       | 37         | 0.27%  | 2.00x    | Tested Profile A at 37ms with Reed-Solomon. Highly valid! |
