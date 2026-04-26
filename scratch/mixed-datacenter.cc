/*
 * SPDX-License-Identifier: GPL-2.0-only
 *
 * Mixed short/long TCP flow study over a simplified data-center bottleneck.
 */

#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-module.h"
#include "ns3/ipv4-global-routing-helper.h"
#include "ns3/network-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/traffic-control-module.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <vector>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("MixedDatacenterSimulation");

namespace
{

enum class FlowKind
{
    Mice,
    Elephant
};

struct FlowSpec
{
    FlowKind kind;
    uint16_t port;
    uint32_t senderIndex;
    uint32_t receiverIndex;
    uint64_t targetBytes;
    double startTime;
    double stopTime;
};

struct QueueSamples
{
    std::vector<std::pair<double, uint32_t>> samples;
    double sum = 0.0;
    uint32_t max = 0;
};

void
EnsureDirectory(const std::string& path)
{
    mkdir(path.c_str(), 0755);
}

std::string
NormalizeProtocol(const std::string& protocol)
{
    if (protocol.rfind("ns3::", 0) == 0)
    {
        return protocol.substr(5);
    }
    return protocol;
}

std::string
ProtocolTypeId(const std::string& protocol)
{
    return "ns3::" + NormalizeProtocol(protocol);
}

double
Percentile(std::vector<double> values, double percentile)
{
    if (values.empty())
    {
        return 0.0;
    }

    std::sort(values.begin(), values.end());
    const double rank = percentile * static_cast<double>(values.size() - 1);
    const auto low = static_cast<std::size_t>(std::floor(rank));
    const auto high = static_cast<std::size_t>(std::ceil(rank));

    if (low == high)
    {
        return values[low];
    }

    const double weight = rank - static_cast<double>(low);
    return values[low] * (1.0 - weight) + values[high] * weight;
}

double
JainFairness(const std::vector<double>& values)
{
    if (values.empty())
    {
        return 0.0;
    }

    const double sum = std::accumulate(values.begin(), values.end(), 0.0);
    const double squareSum =
        std::inner_product(values.begin(), values.end(), values.begin(), 0.0);

    if (squareSum == 0.0)
    {
        return 0.0;
    }

    return (sum * sum) / (static_cast<double>(values.size()) * squareSum);
}

void
SampleQueue(Ptr<QueueDisc> queue, QueueSamples* queueSamples, Time interval, Time stopTime)
{
    const uint32_t currentSize = queue->GetCurrentSize().GetValue();
    queueSamples->samples.emplace_back(Simulator::Now().GetSeconds(), currentSize);
    queueSamples->sum += currentSize;
    queueSamples->max = std::max(queueSamples->max, currentSize);

    if (Simulator::Now() + interval <= stopTime)
    {
        Simulator::Schedule(interval, &SampleQueue, queue, queueSamples, interval, stopTime);
    }
}

void
WriteQueueTrace(const std::string& fileName, const QueueSamples& queueSamples)
{
    std::ofstream out(fileName);
    out << "time_s,queue_occupancy_packets\n";
    for (const auto& sample : queueSamples.samples)
    {
        out << std::fixed << std::setprecision(6) << sample.first << "," << sample.second << "\n";
    }
}

void
AppendSummaryHeaderIfNeeded(const std::string& fileName)
{
    std::ifstream existing(fileName);
    if (existing.good() && existing.peek() != std::ifstream::traits_type::eof())
    {
        return;
    }

    std::ofstream out(fileName, std::ios::app);
    out << "protocol,queue_type,run_id,num_mice_flows,num_elephant_flows,mice_size_bytes,"
        << "elephant_size_bytes,avg_mice_fct_ms,p95_mice_fct_ms,"
        << "avg_elephant_throughput_mbps,packet_loss_count,packet_loss_rate,"
        << "avg_queue_occupancy,max_queue_occupancy,fairness_index,avg_latency_ms,"
        << "avg_jitter_ms\n";
}

} // namespace

int
main(int argc, char* argv[])
{
    std::string protocol = "TcpCubic";
    std::string queueType = "DropTail";
    uint32_t runId = 1;
    uint32_t numSenders = 8;
    uint32_t numReceivers = 8;
    uint32_t numMiceFlows = 20;
    uint32_t numElephantFlows = 4;
    uint64_t miceSizeBytes = 10 * 1024;
    uint64_t elephantSizeBytes = 1024 * 1024;
    double simulationTime = 20.0;
    double elephantStartTime = 0.5;
    double miceStartMin = 1.0;
    double miceStartMax = 8.0;
    std::string accessRate = "1Gbps";
    std::string accessDelay = "100us";
    std::string bottleneckRate = "50Mbps";
    std::string bottleneckDelay = "1ms";
    std::string queueSize = "100p";
    double queueSampleIntervalMs = 1.0;
    std::string resultsDir = "results";

    CommandLine cmd(__FILE__);
    cmd.AddValue("protocol", "TCP variant: TcpCubic, TcpNewReno, or TcpDctcp", protocol);
    cmd.AddValue("queueType", "Bottleneck queue: DropTail or RED", queueType);
    cmd.AddValue("runId", "Run identifier and RNG run number", runId);
    cmd.AddValue("numSenders", "Number of sender hosts", numSenders);
    cmd.AddValue("numReceivers", "Number of receiver hosts", numReceivers);
    cmd.AddValue("numMiceFlows", "Number of short flows", numMiceFlows);
    cmd.AddValue("numElephantFlows", "Number of long flows", numElephantFlows);
    cmd.AddValue("miceSizeBytes", "Mice flow size in bytes", miceSizeBytes);
    cmd.AddValue("elephantSizeBytes", "Elephant flow size in bytes", elephantSizeBytes);
    cmd.AddValue("simulationTime", "Simulation duration in seconds", simulationTime);
    cmd.AddValue("elephantStartTime", "Start time for elephant flows", elephantStartTime);
    cmd.AddValue("miceStartMin", "Earliest randomized mice start time", miceStartMin);
    cmd.AddValue("miceStartMax", "Latest randomized mice start time", miceStartMax);
    cmd.AddValue("accessRate", "Sender/receiver access link data rate", accessRate);
    cmd.AddValue("accessDelay", "Sender/receiver access link delay", accessDelay);
    cmd.AddValue("bottleneckRate", "Shared bottleneck link data rate", bottleneckRate);
    cmd.AddValue("bottleneckDelay", "Shared bottleneck link delay", bottleneckDelay);
    cmd.AddValue("queueSize", "Bottleneck queue-disc size", queueSize);
    cmd.AddValue("queueSampleIntervalMs", "Queue sampling interval in milliseconds", queueSampleIntervalMs);
    cmd.AddValue("resultsDir", "Directory for CSV outputs", resultsDir);
    cmd.Parse(argc, argv);

    protocol = NormalizeProtocol(protocol);
    queueType = queueType == "red" ? "RED" : queueType;
    queueType = queueType == "droptail" ? "DropTail" : queueType;

    TypeId tcpTid;
    NS_ABORT_MSG_UNLESS(TypeId::LookupByNameFailSafe(ProtocolTypeId(protocol), &tcpTid),
                        "Unknown TCP TypeId " << ProtocolTypeId(protocol));
    NS_ABORT_MSG_UNLESS(queueType == "DropTail" || queueType == "RED",
                        "queueType must be DropTail or RED");
    NS_ABORT_MSG_UNLESS(numSenders > 0 && numReceivers > 0, "Need at least one sender and receiver");

    SeedManager::SetSeed(1);
    SeedManager::SetRun(runId);

    Config::SetDefault("ns3::TcpL4Protocol::SocketType", TypeIdValue(tcpTid));
    Config::SetDefault("ns3::TcpSocket::SegmentSize", UintegerValue(1448));
    Config::SetDefault("ns3::TcpSocket::SndBufSize", UintegerValue(1 << 20));
    Config::SetDefault("ns3::TcpSocket::RcvBufSize", UintegerValue(1 << 20));
    Config::SetDefault("ns3::TcpSocketBase::Sack", BooleanValue(true));
    Config::SetDefault("ns3::DropTailQueue<Packet>::MaxSize", QueueSizeValue(QueueSize("1p")));

    if (protocol == "TcpDctcp")
    {
        Config::SetDefault("ns3::RedQueueDisc::UseEcn", BooleanValue(queueType == "RED"));
        Config::SetDefault("ns3::RedQueueDisc::UseHardDrop", BooleanValue(false));
        Config::SetDefault("ns3::RedQueueDisc::QW", DoubleValue(1.0));
        Config::SetDefault("ns3::RedQueueDisc::MinTh", DoubleValue(20));
        Config::SetDefault("ns3::RedQueueDisc::MaxTh", DoubleValue(60));
    }

    NodeContainer senders;
    senders.Create(numSenders);
    NodeContainer receivers;
    receivers.Create(numReceivers);
    Ptr<Node> leftSwitch = CreateObject<Node>();
    Ptr<Node> rightSwitch = CreateObject<Node>();

    NodeContainer allNodes;
    allNodes.Add(senders);
    allNodes.Add(receivers);
    allNodes.Add(leftSwitch);
    allNodes.Add(rightSwitch);

    PointToPointHelper accessLink;
    accessLink.SetDeviceAttribute("DataRate", StringValue(accessRate));
    accessLink.SetChannelAttribute("Delay", StringValue(accessDelay));
    accessLink.SetQueue("ns3::DropTailQueue", "MaxSize", StringValue("1p"));

    PointToPointHelper bottleneckLink;
    bottleneckLink.SetDeviceAttribute("DataRate", StringValue(bottleneckRate));
    bottleneckLink.SetChannelAttribute("Delay", StringValue(bottleneckDelay));
    bottleneckLink.SetQueue("ns3::DropTailQueue", "MaxSize", StringValue("1p"));

    std::vector<NetDeviceContainer> senderDevices;
    std::vector<NetDeviceContainer> receiverDevices;
    senderDevices.reserve(numSenders);
    receiverDevices.reserve(numReceivers);

    for (uint32_t i = 0; i < numSenders; ++i)
    {
        senderDevices.push_back(accessLink.Install(senders.Get(i), leftSwitch));
    }

    NetDeviceContainer bottleneckDevices = bottleneckLink.Install(leftSwitch, rightSwitch);

    for (uint32_t i = 0; i < numReceivers; ++i)
    {
        receiverDevices.push_back(accessLink.Install(rightSwitch, receivers.Get(i)));
    }

    InternetStackHelper internet;
    internet.Install(allNodes);

    TrafficControlHelper accessTch;
    accessTch.SetRootQueueDisc("ns3::PfifoFastQueueDisc", "MaxSize", QueueSizeValue(QueueSize("1000p")));
    for (auto& devices : senderDevices)
    {
        accessTch.Install(devices);
    }
    for (auto& devices : receiverDevices)
    {
        accessTch.Install(devices);
    }

    TrafficControlHelper bottleneckTch;
    if (queueType == "RED")
    {
        bottleneckTch.SetRootQueueDisc("ns3::RedQueueDisc",
                                       "MaxSize",
                                       QueueSizeValue(QueueSize(queueSize)),
                                       "LinkBandwidth",
                                       StringValue(bottleneckRate),
                                       "LinkDelay",
                                       StringValue(bottleneckDelay),
                                       "MeanPktSize",
                                       UintegerValue(1500));
    }
    else
    {
        bottleneckTch.SetRootQueueDisc("ns3::PfifoFastQueueDisc",
                                       "MaxSize",
                                       QueueSizeValue(QueueSize(queueSize)));
    }
    QueueDiscContainer bottleneckQueueDiscs = bottleneckTch.Install(bottleneckDevices);
    Ptr<QueueDisc> bottleneckQueue = bottleneckQueueDiscs.Get(0);

    Ipv4AddressHelper address;
    std::vector<Ipv4InterfaceContainer> senderInterfaces;
    std::vector<Ipv4InterfaceContainer> receiverInterfaces;
    senderInterfaces.reserve(numSenders);
    receiverInterfaces.reserve(numReceivers);

    for (uint32_t i = 0; i < numSenders; ++i)
    {
        std::ostringstream subnet;
        subnet << "10.1." << i + 1 << ".0";
        address.SetBase(subnet.str().c_str(), "255.255.255.0");
        senderInterfaces.push_back(address.Assign(senderDevices[i]));
    }

    address.SetBase("10.2.1.0", "255.255.255.0");
    address.Assign(bottleneckDevices);

    for (uint32_t i = 0; i < numReceivers; ++i)
    {
        std::ostringstream subnet;
        subnet << "10.3." << i + 1 << ".0";
        address.SetBase(subnet.str().c_str(), "255.255.255.0");
        receiverInterfaces.push_back(address.Assign(receiverDevices[i]));
    }

    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    Ptr<UniformRandomVariable> miceStartRv = CreateObject<UniformRandomVariable>();
    miceStartRv->SetAttribute("Min", DoubleValue(miceStartMin));
    miceStartRv->SetAttribute("Max", DoubleValue(miceStartMax));

    std::vector<FlowSpec> flows;
    flows.reserve(numElephantFlows + numMiceFlows);
    uint16_t nextPort = 50000;

    for (uint32_t i = 0; i < numElephantFlows; ++i)
    {
        flows.push_back({FlowKind::Elephant,
                         nextPort++,
                         i % numSenders,
                         i % numReceivers,
                         elephantSizeBytes,
                         elephantStartTime + 0.1 * i,
                         simulationTime});
    }

    for (uint32_t i = 0; i < numMiceFlows; ++i)
    {
        flows.push_back({FlowKind::Mice,
                         nextPort++,
                         (i + numElephantFlows) % numSenders,
                         (i * 3 + 1) % numReceivers,
                         miceSizeBytes,
                         miceStartRv->GetValue(),
                         simulationTime});
    }

    std::map<uint16_t, FlowSpec> flowByPort;
    ApplicationContainer allApplications;

    for (const auto& flow : flows)
    {
        flowByPort.emplace(flow.port, flow);

        PacketSinkHelper sinkHelper("ns3::TcpSocketFactory",
                                    InetSocketAddress(Ipv4Address::GetAny(), flow.port));
        ApplicationContainer sinkApp = sinkHelper.Install(receivers.Get(flow.receiverIndex));
        sinkApp.Start(Seconds(0.0));
        sinkApp.Stop(Seconds(simulationTime + 1.0));
        allApplications.Add(sinkApp);

        const Ipv4Address receiverAddress = receiverInterfaces[flow.receiverIndex].GetAddress(1);
        BulkSendHelper sourceHelper("ns3::TcpSocketFactory",
                                    InetSocketAddress(receiverAddress, flow.port));
        sourceHelper.SetAttribute("MaxBytes", UintegerValue(flow.targetBytes));
        sourceHelper.SetAttribute("SendSize", UintegerValue(1448));
        ApplicationContainer sourceApp = sourceHelper.Install(senders.Get(flow.senderIndex));
        sourceApp.Start(Seconds(flow.startTime));
        sourceApp.Stop(Seconds(flow.stopTime));
        allApplications.Add(sourceApp);
    }

    EnsureDirectory(resultsDir);
    EnsureDirectory(resultsDir + "/logs");

    QueueSamples queueSamples;
    const Time stopTime = Seconds(simulationTime);
    Simulator::ScheduleNow(&SampleQueue,
                           bottleneckQueue,
                           &queueSamples,
                           MilliSeconds(queueSampleIntervalMs),
                           stopTime);

    FlowMonitorHelper flowMonitorHelper;
    Ptr<FlowMonitor> monitor = flowMonitorHelper.InstallAll();

    Simulator::Stop(Seconds(simulationTime + 1.0));
    Simulator::Run();
    monitor->CheckForLostPackets();

    Ptr<Ipv4FlowClassifier> classifier =
        DynamicCast<Ipv4FlowClassifier>(flowMonitorHelper.GetClassifier());
    const auto stats = monitor->GetFlowStats();

    std::vector<double> miceFctsMs;
    std::vector<double> elephantThroughputsMbps;
    std::vector<double> allFlowThroughputsMbps;
    uint64_t txPackets = 0;
    uint64_t packetLossCount = 0;
    double delaySumSeconds = 0.0;
    double jitterSumSeconds = 0.0;
    uint64_t delayPacketCount = 0;
    uint64_t jitterPacketCount = 0;

    for (const auto& entry : stats)
    {
        const Ipv4FlowClassifier::FiveTuple tuple = classifier->FindFlow(entry.first);
        auto specIt = flowByPort.find(tuple.destinationPort);
        if (specIt == flowByPort.end())
        {
            continue;
        }

        const FlowMonitor::FlowStats& flowStats = entry.second;
        const FlowSpec& spec = specIt->second;
        txPackets += flowStats.txPackets;
        if (flowStats.txPackets > flowStats.rxPackets)
        {
            packetLossCount += flowStats.txPackets - flowStats.rxPackets;
        }

        if (flowStats.rxPackets > 0)
        {
            delaySumSeconds += flowStats.delaySum.GetSeconds();
            delayPacketCount += flowStats.rxPackets;
        }
        if (flowStats.rxPackets > 1)
        {
            jitterSumSeconds += flowStats.jitterSum.GetSeconds();
            jitterPacketCount += flowStats.rxPackets - 1;
        }

        const double duration =
            std::max(1e-9,
                     flowStats.timeLastRxPacket.GetSeconds() -
                         flowStats.timeFirstTxPacket.GetSeconds());
        const double throughputMbps =
            static_cast<double>(flowStats.rxBytes) * 8.0 / duration / 1000000.0;
        allFlowThroughputsMbps.push_back(throughputMbps);

        if (spec.kind == FlowKind::Mice)
        {
            const double completionMs =
                (flowStats.rxPackets == 0
                     ? (simulationTime - spec.startTime)
                     : (flowStats.timeLastRxPacket.GetSeconds() - spec.startTime)) *
                1000.0;
            miceFctsMs.push_back(std::max(0.0, completionMs));
        }
        else
        {
            elephantThroughputsMbps.push_back(throughputMbps);
        }
    }

    const double avgMiceFctMs =
        miceFctsMs.empty()
            ? 0.0
            : std::accumulate(miceFctsMs.begin(), miceFctsMs.end(), 0.0) /
                  static_cast<double>(miceFctsMs.size());
    const double p95MiceFctMs = Percentile(miceFctsMs, 0.95);
    const double avgElephantThroughputMbps =
        elephantThroughputsMbps.empty()
            ? 0.0
            : std::accumulate(elephantThroughputsMbps.begin(), elephantThroughputsMbps.end(), 0.0) /
                  static_cast<double>(elephantThroughputsMbps.size());
    const double packetLossRate =
        txPackets == 0 ? 0.0 : static_cast<double>(packetLossCount) / static_cast<double>(txPackets);
    const double avgQueueOccupancy =
        queueSamples.samples.empty()
            ? 0.0
            : queueSamples.sum / static_cast<double>(queueSamples.samples.size());
    const double fairnessIndex = JainFairness(allFlowThroughputsMbps);
    const double avgLatencyMs =
        delayPacketCount == 0 ? 0.0 : delaySumSeconds / static_cast<double>(delayPacketCount) * 1000.0;
    const double avgJitterMs =
        jitterPacketCount == 0
            ? 0.0
            : jitterSumSeconds / static_cast<double>(jitterPacketCount) * 1000.0;

    std::ostringstream queueTraceName;
    queueTraceName << resultsDir << "/logs/queue_" << protocol << "_" << queueType << "_run" << runId
                   << ".csv";
    WriteQueueTrace(queueTraceName.str(), queueSamples);

    const std::string summaryFile = resultsDir + "/results_summary.csv";
    AppendSummaryHeaderIfNeeded(summaryFile);
    std::ofstream summary(summaryFile, std::ios::app);
    summary << protocol << "," << queueType << "," << runId << "," << numMiceFlows << ","
            << numElephantFlows << "," << miceSizeBytes << "," << elephantSizeBytes << ","
            << std::fixed << std::setprecision(6) << avgMiceFctMs << "," << p95MiceFctMs << ","
            << avgElephantThroughputMbps << "," << packetLossCount << "," << packetLossRate << ","
            << avgQueueOccupancy << "," << queueSamples.max << "," << fairnessIndex << ","
            << avgLatencyMs << "," << avgJitterMs << "\n";

    std::cout << "protocol=" << protocol << " queueType=" << queueType << " runId=" << runId
              << " avg_mice_fct_ms=" << avgMiceFctMs
              << " avg_elephant_throughput_mbps=" << avgElephantThroughputMbps
              << " packet_loss_count=" << packetLossCount
              << " avg_queue_occupancy=" << avgQueueOccupancy << std::endl;

    Simulator::Destroy();
    return 0;
}
