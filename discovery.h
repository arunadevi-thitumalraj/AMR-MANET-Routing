// Sink-originated, loop-free path vectors. All observations require actual
// UDP reception. Each relay transmits at most once per numbered round.
using Path = vector<int>;
Ptr<Socket> radio[50];
Path known[50], hint;
bool queued[50];
int epoch = -1, tx = 0, bytesSent = 0, rx = 0, found = 0, matched = 0;
double acquisition = 0;
#include "wave.h"
bool preferred(int a, int b) {
  for (size_t i = 1; i < hint.size(); ++i)
    if (hint[i - 1] == a && hint[i] == b)
      return true;
  return false;
}
double merit(const Path &p) {
  double z = p.size();
  for (size_t i = 1; i < p.size(); ++i)
    if (preferred(p[i - 1], p[i]))
      z -= .24;
  return z;
}
void advertise(int i, int round) {
  if (round != epoch || known[i].empty())
    return;
  vector<uint8_t> payload{uint8_t(epoch), uint8_t(hint.size())};
  payload.insert(payload.end(), hint.begin(), hint.end());
  payload.insert(payload.end(), known[i].begin(), known[i].end());
  auto p = Create<Packet>(payload.data(), payload.size());
  int sent = radio[i]->SendTo(
      p, 0, InetSocketAddress(Ipv4Address("10.1.0.255"), 9091));
  if (sent > 0) {
    tx++;
    bytesSent += sent;
  }
}
void listenPath(int i, Ptr<Socket> sock) {
  while (auto p = sock->Recv()) {
    vector<uint8_t> b(p->GetSize());
    p->CopyData(b.data(), b.size());
    if (b.size() < 3 || int(b[0]) != epoch || 2u + b[1] >= b.size())
      continue;
    rx++;
    Path proposal(b.begin() + 2 + b[1], b.end());
    if (find(proposal.begin(), proposal.end(), i) != proposal.end())
      continue;
    int toward = proposal.front();
    proposal.insert(proposal.begin(), i);
    if (!known[i].empty() && merit(known[i]) <= merit(proposal))
      continue;
    if (i == 0 && known[i].empty())
      acquisition += Simulator::Now().GetSeconds() - 5 * epoch;
    known[i] = proposal;
    if (!queued[i] && i != 0) {
      queued[i] = true;
      double wait = (preferred(i, toward) ? .25 : 1.7) +
                    .072 * ((i * 17 + epoch * 7) % 47);
      Simulator::Schedule(Seconds(wait / 1000), advertise, i, epoch);
    }
  }
}
void discoveryInit(NodeContainer nodes) {
  for (int i = 0; i < 50; i++) {
    radio[i] =
        Socket::CreateSocket(nodes.Get(i), UdpSocketFactory::GetTypeId());
    radio[i]->SetAllowBroadcast(true);
    NS_ABORT_IF(radio[i]->Bind(InetSocketAddress(Ipv4Address::GetAny(), 9091)) <
                0);
    radio[i]->SetRecvCallback(
        MakeBoundCallback(wave ? &hearMetric : &listenPath, i));
  }
}
void discover(int round, Path guide) {
  epoch = round;
  hint = guide;
  for (int i = 0; i < 50; i++) {
    queued[i] = false;
    known[i].clear();
  }
  known[49] = {49};
  if (wave)
    startWave();
  else
    advertise(49, epoch);
}
