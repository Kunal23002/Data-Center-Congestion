# Results Tables

## Table 1: Experiment Matrix

| Combination | TCP Protocol | Queue Method | DCTCP Validity | Purpose |
|---|---|---|---|---|
| TcpCubic + DropTail | TCP Cubic | DropTail-style FIFO | Not applicable | Baseline modern TCP with simple packet-drop queueing |
| TcpCubic + RED | TCP Cubic | RED | Not applicable | Tests whether active queue management improves Cubic behavior |
| TcpNewReno + DropTail | TCP NewReno | DropTail-style FIFO | Not applicable | Classic loss-based TCP baseline |
| TcpNewReno + RED | TCP NewReno | RED | Not applicable | Tests NewReno with earlier congestion signaling from RED |
| TcpDctcp + RED | DCTCP | RED with ECN-oriented settings | Valid and meaningful | Main data-center-specific configuration |
| TcpDctcp + DropTail | DCTCP | DropTail-style FIFO | Runs, but less meaningful | Compatibility comparison because DropTail does not provide ECN-style marking |

## Table 2: Summary of Measured Results

| Combination | Avg Mice FCT (ms) | P95 Mice FCT (ms) | Avg Elephant Throughput (Mbps) | Packet Loss Count | Packet Loss Rate | Avg Queue Occupancy | Fairness Index | Avg Latency (ms) | Avg Jitter (ms) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| TcpCubic + DropTail | 7.77 | 7.77 | 13.24 | 114 | 3.51% | 1.53 | 0.828 | 11.50 | 0.216 |
| TcpCubic + RED | 8.20 | 8.20 | 13.18 | 83 | 2.58% | 0.44 | 0.887 | 4.48 | 0.200 |
| TcpNewReno + DropTail | 7.81 | 7.81 | 31.32 | 164 | 4.98% | 1.99 | 0.742 | 14.40 | 0.283 |
| TcpNewReno + RED | 8.64 | 8.64 | 14.77 | 149 | 4.54% | 0.53 | 0.907 | 5.04 | 0.236 |
| TcpDctcp + RED | 8.55 | 8.55 | 28.15 | 67 | 2.09% | 1.63 | 0.752 | 12.13 | 0.297 |
| TcpDctcp + DropTail | 8.54 | 8.54 | 11.31 | 368 | 10.51% | 1.99 | 0.932 | 14.40 | 0.248 |

## How To Use These Tables

Use Table 1 to explain what was tested and why each combination matters. Use Table 2 to support the results slides with exact measured values. The graph figures are useful for visual comparison, while this table provides the precise numbers behind those graphs.
