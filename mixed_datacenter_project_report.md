# Simulation of Congestion Control for Mixed Short and Long Flows in Data Center Networks

## Abstract

This project studies how different TCP congestion control protocols behave when short mice flows and long elephant flows share the same bottleneck in a data center-like network. The simulation was built in ns-3 using a simplified leaf-spine-inspired topology with eight sender hosts, eight receiver hosts, two switch/router nodes, and one shared bottleneck link. The traffic workload contains 20 mice flows of 10 KB each and 4 elephant flows of 1 MB each, with elephant flows starting early and mice flows starting later at randomized times. The experiment compares TCP Cubic, TCP NewReno, and DCTCP across DropTail and RED queue management configurations. Metrics were collected for mice flow completion time, elephant throughput, packet loss, queue occupancy, Jain fairness index, latency, and jitter. Python-based post-processing was used to generate graphs from CSV logs so that the behavior of every protocol and queue combination can be compared clearly. The final goal is to identify which TCP and queue management combination provides the best trade-off between fast short-flow completion, strong long-flow throughput, low packet loss, and stable queue behavior.

## Methodology

The methodology followed a structured simulation workflow: first, a simplified data center bottleneck topology was created in ns-3 using point-to-point links, eight senders, eight receivers, and two middle switch/router nodes; second, finite TCP flows were generated using `BulkSendHelper` and `PacketSinkHelper`, with 20 short mice flows and 4 long elephant flows crossing the same bottleneck; third, TCP variants were switched using the ns-3 `TcpL4Protocol::SocketType` setting for `TcpCubic`, `TcpNewReno`, and `TcpDctcp`; fourth, bottleneck queue management was varied between DropTail-style FIFO behavior and RED, with ECN-oriented RED settings enabled for DCTCP; fifth, FlowMonitor and queue sampling were used to collect flow completion time, throughput, packet loss, queue occupancy, fairness, latency, and jitter; sixth, each protocol and queue combination was run as a separate experiment and appended to `results/results_summary.csv`; finally, `analysis/plot_results.py` was used to generate comparison graphs and queue occupancy plots from the collected data.

## Results and Conclusions

The experiment covered six combinations: `TcpCubic + DropTail`, `TcpCubic + RED`, `TcpNewReno + DropTail`, `TcpNewReno + RED`, `TcpDctcp + RED`, and `TcpDctcp + DropTail`. The first four combinations form the main Phase 1 matrix, while DCTCP was added after confirming that ns-3 supports `TcpDctcp` and that RED can be configured with ECN marking. The generated graphs show that all combinations were evaluated across multiple performance dimensions rather than only one metric.

The exact experiment matrix and measured values are summarized in `analysis/results_tables.md`.

![Average mice flow completion time](analysis/graphs/avg_mice_fct_ms.png)

![95th percentile mice flow completion time](analysis/graphs/p95_mice_fct_ms.png)

![Average elephant throughput](analysis/graphs/avg_elephant_throughput_mbps.png)

![Side-by-side mice FCT and elephant throughput](analysis/graphs/mice_fct_vs_elephant_throughput.png)

![Normalized mice and elephant flow trade-off](analysis/graphs/normalized_mice_elephant_tradeoff.png)

![Packet loss count](analysis/graphs/packet_loss_count.png)

![Packet loss rate](analysis/graphs/packet_loss_rate.png)

![Average queue occupancy](analysis/graphs/avg_queue_occupancy.png)

![Average latency](analysis/graphs/avg_latency_ms.png)

![Packet loss and queue occupancy comparison](analysis/graphs/loss_vs_queue_occupancy.png)

![Latency and jitter comparison](analysis/graphs/latency_vs_jitter.png)

![Overall performance score](analysis/graphs/overall_performance_score.png)

![Jain fairness index](analysis/graphs/fairness_index.png)

![Bottleneck queue occupancy over time](analysis/graphs/queue_occupancy_over_time.png)

From the collected results, mice flow completion times were close across all configurations, with `TcpCubic + DropTail` giving the lowest average mice FCT at about 7.77 ms and `TcpNewReno + RED` giving the highest at about 8.64 ms. For elephant throughput, `TcpNewReno + DropTail` achieved the highest average throughput at about 31.32 Mbps, while `TcpDctcp + RED` also performed strongly at about 28.15 Mbps. Packet loss was lowest for `TcpDctcp + RED`, with 67 lost packets and a loss rate of about 2.09%, showing the benefit of ECN-aware congestion signaling. RED generally reduced average queue occupancy compared with DropTail for Cubic and NewReno, which indicates better queue control and lower buffering pressure. Fairness was strongest for `TcpDctcp + DropTail` and `TcpNewReno + RED`, although DCTCP with DropTail is less meaningful scientifically because DCTCP is designed to react to ECN marking rather than only packet drops.

Overall, the strongest practical combination is `TcpDctcp + RED` because it provides high elephant throughput, the lowest packet loss, and a valid ECN-based congestion-control setup. If DCTCP is excluded from the main comparison, `TcpCubic + RED` is a balanced baseline because it reduces packet loss and queue occupancy compared with `TcpCubic + DropTail` while keeping mice flow completion time close. The results demonstrate that queue management has a significant impact on packet loss and queue behavior, while congestion control affects long-flow throughput and fairness. This confirms that a mixed mice-and-elephant workload is useful for studying data center congestion because it exposes trade-offs between short-flow latency and long-flow throughput. The generated CSV logs and graphs provide enough evidence to show that the project carried out an extensive comparison across protocols, queue disciplines, and network performance metrics.