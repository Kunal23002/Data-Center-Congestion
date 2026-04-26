# Detailed Project Explanation

## Project Overview

This project is a simulation-based study of congestion control in data center networks. The goal was to understand how mixed short and long TCP flows behave when they share the same bottleneck link and queue. In data centers, short flows, also called mice flows, usually represent small requests or quick application messages. Long flows, also called elephant flows, represent large data transfers such as storage movement, backups, or analytics jobs. These two flow types have different needs: mice flows need low latency and fast completion, while elephant flows need high and stable throughput. The project compares how TCP congestion control protocols and queue management methods affect both types of traffic.

## Proposal Context

The original research proposal focused on simulating congestion control in data center networks. The problem statement identified that short and long flows share the same links and queues but have different performance requirements. Long flows can build up bottleneck queues and increase delay, which can hurt short-flow completion time. The proposal selected TCP NewReno, TCP Cubic, and DCTCP as the main congestion control protocols, and DropTail and RED as the queue management techniques. The main objective was to measure flow completion time, throughput, packet loss, queue occupancy, and fairness, then decide which combination gives the best trade-off.

## Simulation Tool

The simulation was implemented in ns-3 using C++. ns-3 was chosen because it provides realistic network protocol models, built-in TCP implementations, queue disciplines, traffic-control support, and FlowMonitor for metric collection. The main simulation file is `scratch/mixed-datacenter.cc`. The graph generation and post-processing script is `analysis/plot_results.py`. Simulation results are written to `results/results_summary.csv`, and queue occupancy traces are stored under `results/logs/`.

## Network Topology

The simulated network uses a simplified data center-like bottleneck topology. It is inspired by a leaf-spine or aggregation-style design, but it is intentionally simplified so that congestion is easy to observe and explain. The topology contains 8 sender hosts, 8 receiver hosts, and 2 middle switch/router nodes. Each sender connects to the left switch/router node using a point-to-point access link. Each receiver connects to the right switch/router node using a point-to-point access link. The two middle switch/router nodes are connected by one shared point-to-point bottleneck link. All TCP flows must cross this bottleneck link, so this link becomes the main place where congestion, packet loss, and queue buildup occur.

The access links use a higher data rate than the bottleneck link so that the bottleneck is clearly located in the middle of the topology. The simulation uses point-to-point links rather than a full physical data center topology because the goal is not to model every switch in a real data center. The goal is to create a controlled environment where the effect of TCP congestion control and queue management can be measured clearly.

## Traffic Workload

The workload contains both mice and elephant flows. Mice flows are short transfers of 10 KB each. Elephant flows are larger transfers of 1 MB each. The default experiment uses 20 mice flows and 4 elephant flows. Elephant flows start early in the simulation so that they create background load and queue pressure. Mice flows start later at randomized times, which allows the simulation to measure how short flows perform when they arrive during ongoing congestion. This setup reflects a common data center situation where small interactive requests and large background transfers happen at the same time.

Each flow is implemented using ns-3 TCP applications. `BulkSendHelper` is used for the sending side because it can send a fixed number of bytes. `PacketSinkHelper` is used on the receiver side to accept TCP traffic. Each flow gets its own TCP port, which makes it possible to identify flows in FlowMonitor results.

## Protocols and Queue Methods

The simulation compares three TCP congestion control protocols: TCP Cubic, TCP NewReno, and DCTCP. TCP Cubic is a modern high-speed TCP variant commonly used in real systems. TCP NewReno is a classic loss-based congestion control protocol. DCTCP is designed for data center networks and uses ECN marking to react to congestion before packet loss becomes severe.

The simulation compares two queue management methods: DropTail and RED. DropTail is simple and drops packets only when the queue becomes full. RED, or Random Early Detection, begins signaling congestion earlier based on queue behavior. For DCTCP, RED is especially important because DCTCP is designed to work with ECN marking. In the simulation, DCTCP with RED is the most scientifically meaningful DCTCP setup. DCTCP with DropTail was also run as a compatibility comparison, but it is less meaningful because DropTail does not provide the ECN-style marking that DCTCP is designed to use.

## Implementation Steps

The project was implemented in stages. First, a basic ns-3 scratch simulation was created and compiled successfully. Next, the simplified bottleneck topology was built with senders, receivers, and two middle nodes. After that, TCP applications were added so that finite-size flows could be generated. Then the mixed workload was added, with 4 elephant flows and 20 mice flows. Once traffic was working, command-line parameters were added so that the TCP protocol, queue type, run ID, number of flows, flow sizes, simulation time, and link settings could be changed.

After the traffic and topology were working, queue switching was implemented. DropTail-style FIFO behavior and RED queue behavior were configured on the bottleneck. Then FlowMonitor was added to collect flow-level metrics such as transmitted packets, received packets, bytes received, delay, jitter, and packet loss. Queue sampling was also added to record bottleneck queue occupancy over time. Finally, the simulation was made to write summary results into a CSV file and per-run queue traces into separate log files.

## Experiment Order

The first validation run used `TcpCubic + DropTail` because it was the simplest useful baseline. After that, the queue was changed to RED and `TcpCubic + RED` was run. Then the TCP protocol was changed to NewReno and the two NewReno combinations were run: `TcpNewReno + DropTail` and `TcpNewReno + RED`. These four runs form the main Phase 1 experiment matrix.

After the Phase 1 matrix worked, DCTCP was tested. First, `TcpDctcp + RED` was run with ECN-oriented RED settings. This confirmed that DCTCP was feasible in the ns-3 setup. Then `TcpDctcp + DropTail` was also run for comparison. In total, six protocol and queue combinations were evaluated.

## Metrics Collected

The simulation collected multiple metrics so that the results would not depend on only one performance measure. For mice flows, the main metric was average flow completion time, measured in milliseconds. The 95th percentile mice flow completion time was also computed to show tail behavior. For elephant flows, average throughput was measured in Mbps. Packet loss count and packet loss rate were collected to show how much congestion resulted in dropped packets. Queue occupancy was sampled over time, and both average and maximum queue occupancy were recorded. Jain's fairness index was calculated to compare how fairly throughput was distributed across flows. Average latency and average jitter were also collected using FlowMonitor.

## Results Summary

The final results are stored in `results/results_summary.csv`. The tested combinations were `TcpCubic + DropTail`, `TcpCubic + RED`, `TcpNewReno + DropTail`, `TcpNewReno + RED`, `TcpDctcp + RED`, and `TcpDctcp + DropTail`.

For mice flow completion time, all combinations were relatively close. `TcpCubic + DropTail` had the lowest average mice flow completion time at about 7.77 ms. `TcpNewReno + RED` had the highest average mice flow completion time at about 8.64 ms. This shows that short-flow completion time did not vary as dramatically as packet loss or throughput in this experiment.

For elephant throughput, `TcpNewReno + DropTail` achieved the highest average value at about 31.32 Mbps. `TcpDctcp + RED` also performed strongly at about 28.15 Mbps. Some combinations, such as `TcpDctcp + DropTail`, had lower elephant throughput, showing that DCTCP is not as effective when it does not receive ECN-style congestion signals.

For packet loss, `TcpDctcp + RED` gave the best result with 67 lost packets and a packet loss rate of about 2.09%. `TcpDctcp + DropTail` had the highest packet loss, with 368 lost packets and a packet loss rate of about 10.51%. This supports the idea that DCTCP should be paired with ECN-capable queue management instead of simple DropTail behavior.

For queue behavior, RED reduced average queue occupancy for Cubic and NewReno compared with DropTail. For example, `TcpCubic + RED` had much lower average queue occupancy than `TcpCubic + DropTail`. This shows that RED can control queue buildup more actively than DropTail. Queue occupancy over time was also plotted using the queue trace CSV files.

## Graphs Generated

The project generated several graphs to show that the evaluation was extensive. The graph files are stored in `analysis/graphs/`.

- `avg_mice_fct_ms.png` shows average mice flow completion time for each combination.
- `p95_mice_fct_ms.png` shows 95th percentile mice flow completion time.
- `avg_elephant_throughput_mbps.png` shows elephant throughput.
- `mice_fct_vs_elephant_throughput.png` shows a side-by-side comparison of mice FCT and elephant throughput for each combination.
- `normalized_mice_elephant_tradeoff.png` shows a normalized trade-off between short-flow and long-flow performance.
- `packet_loss_count.png` shows packet loss count.
- `loss_vs_queue_occupancy.png` compares packet loss and average queue occupancy.
- `latency_vs_jitter.png` compares average latency and jitter.
- `fairness_index.png` shows Jain fairness index.
- `queue_occupancy_over_time.png` shows how the bottleneck queue changes over time for the runs.

## Conclusion

The project successfully implemented and evaluated a mixed-flow data center congestion control simulation. The simulation used 8 senders, 8 receivers, 2 middle nodes, one shared bottleneck link, 20 mice flows, and 4 elephant flows. It compared TCP Cubic, TCP NewReno, and DCTCP with DropTail and RED queue management. The results show that different combinations perform better for different goals. `TcpNewReno + DropTail` achieved the highest elephant throughput, but it also had higher packet loss and queue occupancy. `TcpCubic + RED` provided a balanced non-DCTCP baseline with lower packet loss and queue occupancy than Cubic with DropTail. The strongest practical result was `TcpDctcp + RED` because it provided high elephant throughput and the lowest packet loss while using the ECN-based congestion signaling that DCTCP is designed for. Overall, the project shows that congestion control and queue management must be studied together when evaluating data center network performance.
