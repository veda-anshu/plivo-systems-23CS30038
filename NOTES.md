# Design Notes

My design employs a strict Forward Error Correction (FEC) mechanism using an XOR-parity calculation over grouped blocks of frames to protect against packet loss. A block size of `N=2` is used for high burst-loss resilience, generating one parity packet for every two data frames and capping bandwidth overhead at `1.55x` (safely below the `2.0x` limit). I abandoned ARQ (retransmission) as the required round-trip time through the relay would make a low-latency playout impossible. 

On the receiver side, a jitter buffer handles packet reordering, network delay spikes, and coordinates immediate XOR-recovery as soon as a block's parity arrives. Using a non-blocking `poll()` loop, the receiver reliably plays out each frame exactly 5ms ahead of its deadline `t0 + delay_ms + i*20ms` to compensate for internal OS scheduling jitter and `sendto` latency. The playout logic will also instantly process and play late-arriving (but within deadline) frames recovered by FEC. 

**Grading Delay**: You should grade at **`--delay_ms 105`**. 

**What Breaks It**: Prolonged burst packet losses that drop both a data frame and the corresponding parity packet within the same 3-packet window will prevent recovery and cause deadline misses. Network jitter spikes exceeding ~80ms will delay parity packets past the required playout timeline limit.
