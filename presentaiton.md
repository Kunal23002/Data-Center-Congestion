# Presentation Content

## Slide 1: Title Slide

**Simulation of Congestion Control for Mixed Short and Long Flows in Data Center Networks**

**Group Members**
- Kunal Elchipuram
- Vishwesh Krishna Hariharakrishnan

**Course**
- CS258 - Computer Communication Systems

**Instructor**
- Prof. Navrati Saxena

---

## Slide 2: Table of Contents

1. Introduction
2. Related Work: Data Center TCP and Congestion Control
3. Related Work: Mice and Elephant Flow Behavior
4. Motivation
5. Problem Statement
6. Proposed Solution
7. Our Idea and Simulation Design
8. Results and Analysis
9. Conclusion
10. References

---

## Slide 3: Introduction

Modern data centers carry many types of network traffic at the same time. Some flows are short and latency-sensitive, often called mice flows, while others are long and throughput-heavy, often called elephant flows. These flows share the same links and switch queues, so congestion control and queue management strongly affect performance. Short flows need fast completion times, while long flows need stable and high throughput. In this project, we use ns-3 to simulate a data center-like network and compare how different TCP congestion control protocols behave under mixed traffic. The main focus is to evaluate the trade-off between low latency, high throughput, low packet loss, and fair bandwidth sharing.

---

## Slide 4: Related Work

**Data Center TCP and Congestion Control**

- TCP NewReno is a classic TCP congestion control algorithm that reacts to packet loss and reduces its congestion window after detecting congestion.
- TCP Cubic is widely used in modern systems and is designed to perform better in high-bandwidth networks by using a cubic growth function for its congestion window.
- DCTCP is designed specifically for data center networks and uses ECN marking to detect congestion before packet drops become severe.
- Prior work such as Alizadeh et al. introduced DCTCP as a way to keep queues small while maintaining high throughput.
- These protocols show that transport-layer behavior has a major effect on latency, throughput, and fairness in congested networks.

---

## Slide 5: Related Work

**Mice and Elephant Flow Behavior**

- Data center traffic often contains a mixture of short mice flows and long elephant flows.
- Mice flows are usually small transfers, such as requests, metadata operations, or short application messages.
- Elephant flows are large transfers, such as storage movement, backups, analytics jobs, or large file transfers.
- Research on mice and elephant flow isolation shows that long flows can fill queues and increase delay for short flows.
- Queue management techniques such as DropTail and RED affect how congestion appears to TCP flows.
- This project builds on these ideas by comparing TCP protocols and queue management methods in the same mixed-flow environment.

---

## Slide 6: Motivation

Data centers support cloud services, web applications, storage systems, and large-scale online platforms. In these environments, even small delays can affect user-facing applications, while low throughput can slow down large-scale data movement. This makes the trade-off between short-flow latency and long-flow throughput important. The project is also motivated by classroom concepts from computer networks, including TCP congestion control, queueing, packet loss, latency, jitter, throughput, and fairness. By building a simulation, we can test different protocol and queue combinations under controlled conditions. The goal is to understand which combination gives the best overall performance for mixed data center traffic.

---

## Slide 7: Problem Statement

Data center networks carry short and long TCP flows at the same time, but these flow types have different performance goals. Short mice flows need low delay and fast flow completion time. Long elephant flows need high and stable throughput. When congestion occurs, elephant flows can build up queues at bottleneck links, which increases delay and harms mice flows. Traditional packet-drop-based congestion signals may react too late, while ECN-based approaches may control queues earlier. The problem is to determine which TCP congestion control protocol and queue management combination provides the best trade-off for mixed mice and elephant traffic.

---

## Slide 8: Solution

We implemented an ns-3 simulation that compares TCP congestion control protocols and queue management techniques using the same network topology and traffic workload. The simulation uses 8 sender hosts, 8 receiver hosts, 2 switch/router nodes, and one shared bottleneck link. The workload contains 20 mice flows of 10 KB each and 4 elephant flows of 1 MB each. We tested TCP Cubic, TCP NewReno, and DCTCP with DropTail and RED queue configurations. For DCTCP, RED was configured with ECN-oriented behavior so that congestion could be signaled through marking rather than only packet drops. The simulation logs metrics into CSV files and uses Python scripts to generate graphs for comparison.

---

## Slide 9: Our Idea

Our idea was to create a simple but meaningful data center-like bottleneck scenario where all flows must compete for the same shared queue. Elephant flows start early so that they create background congestion, and mice flows start later at randomized times so that their completion time is affected by the existing traffic. This makes the experiment useful for observing how different TCP protocols handle queue pressure. We first built a working single simulation, then added mixed mice and elephant traffic, then added protocol switching, queue switching, metric logging, and graph generation. The final comparison includes `TcpCubic + DropTail`, `TcpCubic + RED`, `TcpNewReno + DropTail`, `TcpNewReno + RED`, `TcpDctcp + RED`, and `TcpDctcp + DropTail`.

**Key graphs used in analysis**

Use `analysis/results_tables.md` for two supporting tables: the experiment matrix and the full numeric results summary.

![Side-by-side mice FCT and elephant throughput](analysis/graphs/mice_fct_vs_elephant_throughput.png)

![Normalized mice and elephant flow trade-off](analysis/graphs/normalized_mice_elephant_tradeoff.png)

![Packet loss rate](analysis/graphs/packet_loss_rate.png)

![Average queue occupancy](analysis/graphs/avg_queue_occupancy.png)

![Average latency](analysis/graphs/avg_latency_ms.png)

![Packet loss and queue occupancy comparison](analysis/graphs/loss_vs_queue_occupancy.png)

![Latency and jitter comparison](analysis/graphs/latency_vs_jitter.png)

![Overall performance score](analysis/graphs/overall_performance_score.png)

![Bottleneck queue occupancy over time](analysis/graphs/queue_occupancy_over_time.png)

---

## Slide 10: Conclusion

The simulation successfully compared multiple TCP and queue management combinations under mixed mice and elephant traffic. The results show that queue management has a clear effect on packet loss and queue occupancy, while TCP congestion control affects throughput and fairness. `TcpDctcp + RED` provided the strongest practical result because it achieved high elephant throughput, the lowest packet loss, and a valid ECN-based congestion control setup. Among the non-DCTCP combinations, `TcpCubic + RED` is a balanced baseline because it reduces packet loss and queue occupancy compared with DropTail while keeping mice flow completion time close. The results confirm that no single metric is enough to judge performance; flow completion time, throughput, loss, queue occupancy, latency, jitter, and fairness must be considered together. Overall, ECN-aware queue management is valuable for data center-style mixed traffic.

---

## Slide 11: References

1. Alizadeh, M., Greenberg, A., Maltz, D., Padhye, J., Patel, P., Prabhakar, B., Sengupta, S., & Sridharan, M. (2010). Data center TCP (DCTCP). *SIGCOMM Computer Communication Review*, 40(4), 63-74.
2. Ha, S., Rhee, I., & Xu, L. (2008). CUBIC: A new TCP-friendly high-speed TCP variant. *SIGOPS Operating Systems Review*, 42(5), 64-74.
3. Cheng, W., Ren, F., Jiang, W., Qian, K., Zhang, T., & Shu, R. (2016). Isolating Mice and Elephant in Data Centers.
4. Tsiknas, K., Aidinidis, P., & Zoiros, K. (2021). Performance evaluation of transport protocols in cloud data center networks. *Photonic Network Communications*, 42.
5. Blanton, E., Allman, M., Fall, K., & Wang, L. (2003). A Conservative Selective Acknowledgement (SACK)-based Loss Recovery Algorithm for TCP. RFC 3517.
6. ns-3 network simulator documentation and examples for TCP, FlowMonitor, RED, and traffic-control queue disciplines.

---

## Slide 12: Thank You

**Thank You**

Questions?

**Simulation of Congestion Control for Mixed Short and Long Flows in Data Center Networks**
