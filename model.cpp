#include <bits/stdc++.h>
using namespace std;
using P = vector<int>;
using X = vector<complex<double>>;
int n, S;
double R = 245, v;
mt19937 gen;
vector<P> paths;
vector<X> xy;
int id(int a, int b) { return a * n + b; }
double dist(int e, int s) { return abs(xy[s][e / n] - xy[s][e % n]); }
vector<vector<double>> C;
vector<P> F;
vector<double> oracle;
vector<vector<int>> repairs;
vector<int> probe, altprobe;
vector<vector<double>> E;
vector<int> ages;
bool small;
int last;
double energy(int i) { return .08 * (i % 5); }
double cost(int e, int s) {
  double r = dist(e, s) / R;
  return 1 + .6 * r * r + energy(e % n);
}
double shortest(int s, vector<vector<int>> &adj, map<int, double> &pen,
                P *res) {
  vector<double> d(n, 1e6);
  P prev(n, -1);
  d[0] = 0;
  priority_queue<pair<double, int>> q;
  q.push({0, 0});
  while (q.size()) {
    auto [neg, a] = q.top();
    q.pop();
    if (-neg > d[a])
      continue;
    if (a == n - 1)
      break;
    for (int b : adj[a]) {
      int e = id(a, b);
      double z = d[a] + cost(e, s) + (pen.count(e) ? pen[e] : 0);
      if (z < d[b])
        d[b] = z, prev[b] = a, q.push({-z, b});
    }
  }
  if (res && prev.back() != -1) {
    for (int i = n - 1; i; i = prev[i])
      res->push_back(id(prev[i], i));
    reverse(res->begin(), res->end());
  }
  return min(25., d.back());
}
void dfs(vector<P> &adj, int a, P &p) {
  if (a == n - 1) {
    paths.push_back(p);
    return;
  }
  for (int b : adj[a]) {
    p.push_back(id(a, b));
    dfs(adj, b, p);
    p.pop_back();
  }
}
// Optional Planner pruning costs apply only to route generation.
bool predictive = false;
X drift;
vector<double> expiryCost;
int reserveFloor = 0;
P priorRoute;
void prepare(int limit, bool independent = false) {
  paths.clear();
  oracle.clear();
  map<int, double> pen;
  for (int s = 0; s <= S + 1; s++) {
    vector<P> adj(n);
    for (int a = 0; a < n; a++)
      for (int b = a + 1; b < n; b++) {
        if (small && last && ages[b] != ages[a] + 1)
          continue;
        if (norm(xy[s][a] - xy[s][b]) <= R * R) {
          adj[a].push_back(b);
          if (!small)
            adj[b].push_back(a);
        }
      }
    if (s == S + 1) {
      if (small) {
        P p;
        dfs(adj, 0, p);
        if (limit > 0 && int(paths.size()) > limit) {
          sort(paths.begin(), paths.end(), [&](auto &a, auto &b) {
            auto z = [&](auto &p) {
              double r = 0;
              for (int e : p)
                r += cost(e, s);
              return r;
            };
            return z(a) < z(b);
          });
          paths.resize(limit);
        }
      } else {
        if (predictive) {
          expiryCost.assign(n * n, 0);
          for (int a = 0; a < n; a++)
            for (int b : adj[a]) {
              auto r = xy.back()[a] - xy.back()[b], w = drift[a] - drift[b];
              double A = norm(w), B = real(conj(r) * w), D = norm(r) - R * R;
              double life =
                  A < 1e-10 ? 1e8 : (sqrt(max(0., B * B - A * D)) - B) / A;
              expiryCost[id(a, b)] =
                  1.3 * exp(-life / 4.) + .48 * pow(abs(r) / R, 8);
            }
        }
        for (int i = 0; i < limit; i++) {
          P p;
          if (predictive && i == 1)
            for (int a = 0; a < n; a++)
              for (int b : adj[a])
                if (expiryCost[id(a, b)] > .02)
                  pen[id(a, b)] += expiryCost[id(a, b)];
          shortest(s, adj, pen, &p);
          if (p.empty())
            break;
          for (int e : p)
            pen[e] += .68;
          if (find(paths.begin(), paths.end(), p) == paths.end())
            paths.push_back(p);
        }
      }
    } else
      oracle.push_back(shortest(s, adj, pen, nullptr));
  }
  if (paths.empty())
    paths.push_back({id(0, n - 1)});
  int L = paths.size();
  C.assign(L, vector<double>(S + 2));
  E = C;
  F.assign(L, P(S + 2, -1));
  repairs.assign(L, P(L));
  probe.clear();
  altprobe.clear();
  for (int i = 0; i < L; i++) {
    auto &p = paths[i];
    for (int j = 0; j < L; j++)
      for (int e : paths[j])
        repairs[i][j] += count(p.begin(), p.end(), e) == 0;
    for (int s = 0; s <= S + 1; s++) {
      for (int e : p) {
        int u = independent && s < S
                    ? (s + int((uint32_t(e) * 2654435761u) % S)) % S
                    : s;
        if (dist(e, u) > R) {
          F[i][s] = e;
          C[i][s] = 25;
          break;
        }
        C[i][s] += cost(e, u);
        E[i][s] += energy(e % n);
      }
      C[i][s] = min(C[i][s], 25.);
    }
  }
  P order;
  for (auto &p : paths)
    for (int e : p)
      if (count(order.begin(), order.end(), e) == 0)
        order.push_back(e);
  sort(order.begin(), order.end(),
       [&](int a, int b) { return dist(a, S + 1) > dist(b, S + 1); });
  probe = {-1};
  for (int e : order) {
    if (probe.size() > 3)
      break;
    probe.push_back(e);
  }
}
struct Plan {
  double val = -1e9;
  int p = 0, k = 0;
  map<int, int> q;
};
bool valid(int i, int j, int e, int k) {
  auto &a = paths[i];
  auto &b = paths[j];
  int h = find(a.begin(), a.end(), e) - a.begin();
  return repairs[i][j] <= k && int(b.size()) > h &&
         equal(a.begin(), a.begin() + h, b.begin()) && b[h] != e;
}
double charge(int i, int j, int s, string m) {
  double z = C[j][s];
  if (m == "NoEnergy" && F[j][s] < 0)
    z -= E[j][s];
  return z + .12 * repairs[i][j] - (m == "WorstCost" ? 0 : oracle[s]);
}
Plan solve(P scenarios, string m) {
  Plan best;
  best.val = 1e9;
  for (int i = 0; i < int(paths.size()); i++) {
    map<int, P> groups;
    for (int s : scenarios)
      groups[(m == "FullInfo" || m == "TwoStage") ? s : F[i][s]].push_back(s);
    for (int k = 0; k <= 4; k++) {
      if ((m == "Planner" || m == "NoExpiry" || m == "FixedMenu" ||
           m == "ZeroVelocity" || m == "PlannerNoProbe") &&
          k < reserveFloor)
        continue;
      if ((m == "FixedK" || m == "FixedReserve" || m == "Recover") && k != 2)
        continue;
      if ((m == "NoRepair" || m == "Robust" || m == "Regret" ||
           m == "Nominal") &&
          k)
        continue;
      Plan a;
      a.p = i;
      a.k = k;
      for (auto &[obs, g] : groups) {
        int e = F[i][g[0]];
        double low = 1e9;
        int choice = i;
        for (int j = 0; j < int(paths.size()); j++) {
          if (j != i && (e < 0 || !valid(i, j, e, k)))
            continue;
          double high = -1e9;
          for (int s : g) {
            double z = charge(i, j, s, m);
            if (m == "Recover" || m == "Robust")
              z += oracle[s];
            high = max(high, z);
          }
          if (high < low)
            low = high, choice = j;
        }
        a.val = max(a.val, low);
        a.q[obs] = choice;
      }
      a.val += .045 * k;
      if (m == "Nominal")
        a.val = C[i][S + 1];
      if (a.val < best.val - 1e-9)
        best = a;
    }
  }
  return best;
}
struct Result {
  double obj, loss, ok, beacon, k, changed, available, hops;
  P route;
};
Result run(string m) {
  double best = 1e9;
  Plan a;
  int b = -1;
  for (int e : probe) {
    if (e != -1 &&
        (m == "PlannerNoProbe" || m == "NoProbe" || m == "FixedReserve" || m == "Nominal" ||
         m == "Recover" || m == "Regret" || m == "Robust" || m == "TwoStage"))
      continue;
    P g[2];
    for (int s = 0; s < S; s++)
      g[e != -1 && dist(e, s) > R].push_back(s);
    if (g[0].empty() || (e != -1 && g[1].empty()))
      continue;
    auto l = solve(g[0], m);
    auto r = e == -1 ? l : solve(g[1], m);
    double z = max(l.val, r.val) + .09 * (e != -1);
    if (z < best - 1e-9) {
      a = (e != -1 && dist(e, S) > R) ? r : l;
      priorRoute = {0};
      for (int arc : paths[l.p])
        priorRoute.push_back(arc % n);
      b = e;
      best = z;
    }
  }
  int i = a.p, j = i, e = F[i][S];
  if (e >= 0) {
    if (m == "FullInfo" || m == "TwoStage") {
      for (int t = 0; t < int(paths.size()); t++)
        if (valid(i, t, e, a.k) && charge(i, t, S, m) < charge(i, j, S, m))
          j = t;
    } else if (a.q.count(e))
      j = a.q[e];
    else
      for (int t = 0; t < int(paths.size()); t++)
        if (valid(i, t, e, a.k) && (j == i || C[t][S + 1] < C[j][S + 1]))
          j = t;
  }
  P p = {0};
  for (int h : paths[j])
    p.push_back(h % n);
  return {best,
          charge(i, j, S, "AgeOnly") + .09 * (b != -1) + .045 * a.k,
          double(F[j][S] < 0),
          double(b != -1),
          double(a.k),
          double(j != i),
          double(oracle[S] < 25),
          double(p.size() - 1),
          p};
}
void save(ostream &o, string m, Result a) {
  o << m << "," << a.obj << "," << a.loss << "," << a.ok << "," << a.beacon
    << "," << a.k << "," << a.changed << "," << a.available << "," << a.hops
    << "\n";
}
int main(int argc, char **argv) {
  int seed = atoi(argv[1]);
  small = argc > 2;
  gen.seed(97531 + seed);
  uniform_real_distribution<double> u(-1, 1);
  if (small) {
    for (int nn : {8, 10, 15, 20, 30})
      for (int ss : {10, 25, 50, 100}) {
        n = nn;
        S = ss;
        last = 1;
        ages.resize(n);
        ages[0] = 0;
        for (int i = 1; i < n - 1; i++)
          ages[i] = 1 + (i - 1) / ((n + 3) / 4);
        ages.back() = ages[n - 2] + 1;
        xy.assign(S + 2, X(n));
        for (int i = 0; i < n; i++)
          xy.back()[i] = {ages[i] * 175., u(gen) * 80};
        for (int s = 0; s <= S; s++)
          for (int i = 0; i < n; i++)
            xy[s][i] = xy.back()[i] + complex<double>(u(gen) * 35, u(gen) * 35);
        P saved;
        for (int lim : {0, 8}) {
          auto start = clock();
          prepare(lim);
          if (lim)
            probe = saved;
          else
            saved = probe;
          auto r = run("AgeOnly");
          cout << seed << "," << n << "," << S << "," << lim << ","
               << paths.size() << "," << r.obj << "," << r.loss << ","
               << 1000. * (clock() - start) / CLOCKS_PER_SEC << "\n";
        }
      }
    return 0;
  }
  int c;
  string mode;
  while (cin >> c >> n >> v >> mode) {
    S = 16;
    xy.assign(S + 2, X(n));
    auto read = [](X &x) {
      for (auto &z : x) {
        double a, b;
        cin >> a >> b;
        z = {a, b};
      }
    };
    read(xy.back());
    X prev = xy.back();
    ofstream f;
    if (!c)
      f.open("trace/new" + to_string(seed));
    for (int t = 0; t < 100; t++) {
      read(xy[S]);
      int age = 5;
      if (t > 0 && t % 3 == 1) {
        xy.back() = prev;
        age = 10;
      }
      if (!c || t % 10 == 0) {
        for (int s = 0; s < S; s++)
          for (int i = 0; i < n; i++) {
            double theta = u(gen) * M_PI;
            xy[s][i] = xy.back()[i] + polar(age * v * sqrt(abs(u(gen))), theta);
          }
        prepare(8);
        auto emit = [&](string m) {
          auto a = run(m);
          cout << seed << "," << c << "," << n << "," << v << "," << mode << ","
               << t << ",";
          save(cout, m, a);
          return a;
        };
        if (!c) {
          f << setprecision(12);
          for (auto z : xy[S])
            f << z.real() << " " << z.imag() << "\n";
        }
        for (string m : {"AgeOnly", "FixedReserve", "Nominal", "NoProbe", "FullInfo",
                         "NoRepair", "FixedK", "WorstCost", "NoEnergy",
                         "Robust", "Regret", "Recover", "TwoStage"}) {
          auto a = emit(m);
          if (!c && (m == "AgeOnly" || m == "FixedReserve" || m == "Nominal" ||
                     m == "NoProbe" || m == "FullInfo")) {
            f << a.route.size();
            for (int i : a.route)
              f << " " << i;
            f << "\n";
            if (m == "FullInfo")
              f.flush();
          }
        }
        prepare(8, true);
        emit("Independent");
        for (int s = 0; s < S; s++)
          for (int i = 0; i < n; i++)
            xy[s][i] = xy.back()[i] + (xy[s][i] - xy.back()[i]) * (5. / age);
        prepare(8);
        emit("NoAge");
      }
      if (age == 5)
        prev = xy.back();
      else
        prev = xy[S];
      xy.back() = xy[S];
    }
  }
  return 0;
}
