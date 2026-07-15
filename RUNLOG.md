# RUNLOG

| Profile | Delay (ms) | Miss % | Overhead | Changes / Notes |
|---------|------------|--------|----------|-----------------|
| A       | 60         | 2.27%  | 1.02x    | Baseline. Fails because dropped packets are never recovered. |
| A       | 100        | 100.0% | 1.24x    | Implemented FEC (N=5) and Jitter Buffer. Misses were 100% due to playout timing issues. |
| A       | 100        | 0.87%  | 1.24x    | Fixed playout timing by sending packets 5ms before the theoretical deadline. |
| A       | 80         | 1.20%  | 1.24x    | Shrunk delay. Misses exceeded 1% cap because N=5 delays parity packet too much. |
| A       | 80         | 0.33%  | 1.38x    | Reduced FEC block size to N=3. Improved burst resilience and reduced delay. |
| A       | 60         | 1.20%  | 1.38x    | Shrunk delay again. Misses exceeded 1% cap due to network jitter maxing out at ~40ms for A. |
| A       | 70         | 0.67%  | 1.38x    | Increased delay. Safe valid result for Profile A. |
| A       | 65         | 0.80%  | 1.38x    | Lowest valid delay for Profile A. |
| B       | 120        | 1.00%  | 1.38x    | Tested Profile B (N=3). Valid but exactly on the 1.00% cap. |
| B       | 120        | 0.80%  | 1.55x    | Reduced FEC block size to N=2 for better burst resilience. Overhead remains well under 2x cap. |
| B       | 100        | 1.00%  | 1.55x    | Shrunk delay on Profile B. Reached 1.00% cap. |
| B       | 90         | 1.73%  | 1.55x    | Shrunk delay further. Exceeded cap. |
| B       | 105        | 0.80%  | 1.55x    | Safely valid result for Profile B. **Locked grading delay here.** |
