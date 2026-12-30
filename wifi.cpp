#include "ns3/aodv-module.h"
#include "ns3/applications-module.h"
#include "ns3/core-module.h"
#include "ns3/dsdv-module.h"
#include "ns3/dsr-module.h"
#include "ns3/internet-module.h"
#include "ns3/mobility-module.h"
#include "ns3/network-module.h"
#include "ns3/olsr-module.h"
#include "ns3/wifi-module.h"
using namespace ns3;
#include <fstream>
using namespace std;
#include "discovery.h"
int main(int argc, char **argv) {
  int s = atoi(argv[1]);
  string m = argv[2], t = argv[3];
  RngSeedManager::SetSeed(718);
  RngSeedManager::SetRun(s);
  NodeContainer n;
  n.Create(50);
  MobilityHelper mh;
  mh.SetMobilityModel("ns3::ConstantPositionMobilityModel");
  mh.Install(n);
  WifiHelper w;
  w.SetStandard(WIFI_STANDARD_80211b);
  w.SetRemoteStationManager("ns3::ConstantRateWifiManager", "DataMode",
                            StringValue("DsssRate11Mbps"), "ControlMode",
                            StringValue("DsssRate1Mbps"));
  YansWifiChannelHelper ch;
  ch.SetPropagationDelay("ns3::ConstantSpeedPropagationDelayModel");
  ch.AddPropagationLoss("ns3::RangePropagationLossModel", "MaxRange",
                        DoubleValue(245));
  YansWifiPhyHelper phy;
  phy.SetChannel(ch.Create());
  WifiMacHelper mac;
  mac.SetType("ns3::AdhocWifiMac");
  auto dev = w.Install(phy, mac, n);
  w.AssignStreams(dev, 100);
  InternetStackHelper stack;
  Ipv4StaticRoutingHelper h;
  AodvHelper a;
  OlsrHelper o;
  DsdvHelper d;
  if (m == "AODV")
    stack.SetRoutingHelper(a);
  else if (m == "OLSR")
    stack.SetRoutingHelper(o);
  else if (m == "DSDV")
    stack.SetRoutingHelper(d);
  else if (m != "DSR")
    stack.SetRoutingHelper(h);
  Config::SetDefault("ns3::TcpSocket::ConnCount", UintegerValue(10));
  stack.Install(n);
  if (m == "DSR") {
    DsrMainHelper dm;
    DsrHelper ds;
    dm.Install(ds, n);
  }
  Ipv4AddressHelper addr;
  addr.SetBase("10.1.0.0", "255.255.255.0");
  auto ip = addr.Assign(dev);
  wave = m == "AMR";
  bool active = wave || m == "GuidedVector" || m == "FloodOnly",
       modern = active || m == "ForecastReplay";
  if (active) {
    waveNodes = n;
    discoveryInit(n);
  }
  bool extra =
      m == "Disjoint" || m == "Geo" || m == "Predict" || m == "Preempt";
  ifstream f((modern ? "vtrace/" : extra ? "geo/" : "trace/") + to_string(s));
  if (!f)
    return 2;
  auto audit = make_shared<ofstream>();
  if (m == "GuidedVector" || wave)
    audit->open(string(argc > 4 ? "fs/" : "fl/") + m + "-" + t + "-" +
                to_string(s) + ".txt");
  for (int j = 0; j < 100; j++) {
    for (int i = 0; i < 50; i++) {
      double x, y;
      f >> x >> y;
      auto p = n.Get(i)->GetObject<MobilityModel>();
      if (j == 0)
        p->SetPosition(Vector(x, y, 0));
      else
        Simulator::Schedule(Seconds(j * 5),
                            [=]() { p->SetPosition(Vector(x, y, 0)); });
    }
    for (string z :
         (modern  ? vector<string>{"ForecastReplay", "Guide"}
          : extra ? vector<string>{"Disjoint", "Geo", "Predict", "Preempt"}
                  : vector<string>{"AgeOnly", "FixedReserve", "Nominal", "NoProbe",
                                   "FullInfo"})) {
      int l;
      f >> l;
      vector<int> path(l);
      for (int &i : path)
        f >> i;
      if (z != m && !(active && z == "Guide"))
        continue;
      if (active)
        Simulator::Schedule(Seconds(j * 5 + .0001), discover, j,
                            (m == "GuidedVector" || wave) ? path : Path{});
      Simulator::Schedule(Seconds(j * 5 + (active ? .080 : 0)), [=]() mutable {
        if (active) {
          if (wave)
            snapshotPath();
          path = known[0];
          if (audit->is_open()) {
            *audit << j;
            for (int k : path)
              *audit << " " << k;
            *audit << "\n";
          }
          if (!path.empty()) {
            found++;
            matched += (path == hint);
          }
        }
        if (t == "TCP")
          for (int i = 1; i < 50; i++) {
            auto r = h.GetStaticRouting(n.Get(i)->GetObject<Ipv4>());
            for (int u = int(r->GetNRoutes()) - 1; u >= 0; u--)
              if (r->GetRoute(u).GetDest() == ip.GetAddress(0))
                r->RemoveRoute(u);
            auto it = find(path.begin(), path.end(), i);
            if (it != path.end() && it != path.begin())
              r->AddHostRouteTo(ip.GetAddress(0), ip.GetAddress(*prev(it)), 1);
            else
              r->AddHostRouteTo(ip.GetAddress(0), Ipv4Address("10.1.0.250"), 1);
          }
        for (int i = 0; i < 49; i++) {
          auto r = h.GetStaticRouting(n.Get(i)->GetObject<Ipv4>());
          for (int u = int(r->GetNRoutes()) - 1; u >= 0; u--)
            if (r->GetRoute(u).GetDest() == ip.GetAddress(49))
              r->RemoveRoute(u);
          auto it = find(path.begin(), path.end(), i);
          if (it != path.end() && next(it) != path.end())
            r->AddHostRouteTo(ip.GetAddress(49), ip.GetAddress(*next(it)), 1);
          else
            r->AddHostRouteTo(ip.GetAddress(49), Ipv4Address("10.1.0.250"), 1);
        }
      });
    }
  }
  if (!f)
    return 3;
  string proto = t == "TCP" ? "ns3::TcpSocketFactory" : "ns3::UdpSocketFactory";
  PacketSinkHelper sink(proto, InetSocketAddress(Ipv4Address::GetAny(), 9000));
  auto dest = sink.Install(n.Get(49));
  dest.Start(Seconds(0));
  OnOffHelper src(proto, InetSocketAddress(ip.GetAddress(49), 9000));
  src.SetConstantRate(DataRate(8192), 512);
  auto app = src.Install(n.Get(0));
  app.Start(Seconds(10.1));
  app.Stop(Seconds(argc > 4 ? 45.15 : 490.15));
  Simulator::Stop(Seconds(argc > 4 ? 50 : 500));
  Simulator::Run();
  cout << s << "," << m << "," << t << ","
       << DynamicCast<PacketSink>(dest.Get(0))->GetTotalRx();
  if (modern)
    cout << "," << tx << "," << bytesSent << "," << rx << "," << found << ","
         << matched << "," << acquisition;
  if (wave)
    cout << "," << checks << "," << acks << "," << fallbackCount;
  cout << endl;
  Simulator::Destroy();
}
