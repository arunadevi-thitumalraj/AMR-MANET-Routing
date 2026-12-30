// Cost-wave discovery. Reports carry epoch/phase, TTL, x, y and cost.
// Only a source without a path launches a reverse expansion.
bool wave = false;
int checks = 0, acks = 0, fallbackCount = 0;
NodeContainer waveNodes;
int parentID[50], horizon;
double bestMetric[50], baseTime;
bool sentReport[50], heardSource = false;
int waveTag = -1;
Vector location(int i) {
  return waveNodes.Get(i)->GetObject<MobilityModel>()->GetPosition();
}
void dispatch(int i, vector<uint8_t> msg) {
  auto p = Create<Packet>(msg.data(), msg.size());
  int n = radio[i]->SendTo(p, 0,
                           InetSocketAddress(Ipv4Address("10.1.0.255"), 9091));
  if (n > 0) {
    tx++;
    bytesSent += n;
    checks++;
  }
}
void sendMetric(int i, int tag, int ttl) {
  if (tag != waveTag || sentReport[i])
    return;
  sentReport[i] = true;
  auto z = location(i);
  int v = min(65535, int(round(bestMetric[i] * 1024)));
  dispatch(i, {uint8_t(tag), uint8_t(ttl), uint8_t(round(z.x * .255)),
               uint8_t(round(z.y * .255)), uint8_t(v >> 8), uint8_t(v & 255)});
}
void hearMetric(int i, Ptr<Socket> sock) {
  Address from;
  while (auto p = sock->RecvFrom(from)) {
    vector<uint8_t> b(p->GetSize());
    p->CopyData(b.data(), b.size());
    if (b.empty() || b[0] != waveTag)
      continue;
    rx++;
    if (b.size() != 6 || sentReport[i])
      continue;
    int j = int(InetSocketAddress::ConvertFrom(from).GetIpv4().Get() & 255) - 1;
    if (j < 0 || j >= 50 || i == j)
      continue;
    auto z = location(i);
    double dx = z.x - b[2] / .255, dy = z.y - b[3] / .255;
    double c = (b[4] * 256 + b[5]) / 1024. + 1 +
               .6 * (dx * dx + dy * dy) / (245. * 245.) +
               .08 * ((waveTag < 128 ? j : i) % 5);
    if (c >= bestMetric[i])
      continue;
    int goal = waveTag < 128 ? 0 : 49;
    if (i != goal && b[1] <= 1)
      continue;
    bestMetric[i] = c;
    parentID[i] = j;
    if (i == goal) {
      if (!heardSource) {
        acquisition += Simulator::Now().GetSeconds() - epoch * 5;
        heardSource = true;
      }

    } else {
      double when =
          baseTime + .0033 * c + .000036 * ((i * 17 + epoch * 7) % 37);
      Simulator::Schedule(
          Seconds(max(.00005, when - Simulator::Now().GetSeconds())),
          sendMetric, i, waveTag, int(b[1]) - 1);
    }
  }
}
void waveStart(int tag, int limit) {
  waveTag = tag;
  baseTime = Simulator::Now().GetSeconds();
  fill(begin(parentID), end(parentID), -1);
  fill(begin(sentReport), end(sentReport), false);

  fill(begin(bestMetric), end(bestMetric), 1e8);
  int root = tag < 128 ? 49 : 0;
  bestMetric[root] = 0;
  sendMetric(root, tag, limit);
}
void snapshotPath() {
  int goal = waveTag < 128 ? 0 : 49;
  if (!heardSource || parentID[goal] < 0)
    return;
  Path p = {goal};
  while (p.back() != 49 - goal && p.size() <= 50) {
    int j = parentID[p.back()];
    NS_ABORT_IF(j < 0 || find(p.begin(), p.end(), j) != p.end());
    p.push_back(j);
  }
  if (goal == 49)
    reverse(p.begin(), p.end());
  known[0] = p;
}
void expand(int round) {
  if (epoch != round || heardSource)
    return;
  snapshotPath();
  fallbackCount++;
  waveStart(epoch + 128, 50);
}
void startWave() {
  heardSource = false;
  horizon = max(1, int(hint.size()) - 1);
  waveStart(epoch, horizon);
  Simulator::Schedule(MilliSeconds(40), expand, epoch);
}
