// Separate executable to preserve the original scenario streams.
#define main reference_entry
#include "model.cpp"
#undef main
int main(int argc, char **argv) {
  int seed = atoi(argv[1]), c;
  string mode;
  S = 16;
  ofstream trace("vtrace/" + to_string(seed));
  trace << setprecision(12);
  while (cin >> c >> n >> v >> mode) {
    vector<X> hist(101, X(n));
    for (auto &frame : hist)
      for (auto &z : frame) {
        double x, y;
        cin >> x >> y;
        z = {x, y};
      }
    xy.assign(S + 2, X(n));
    for (int t = 0; t < 100; t += (c ? 10 : 1)) {
      int d = t - (t % 3 == 1), age = 5 * (t + 1 - d);
      xy[S] = hist[t + 1];
      drift.resize(n);
      for (int i = 0; i < n; i++) {
        drift[i] = (hist[d][i] - hist[max(0, d - 1)][i]) / 5.;
        if (mode == "GM")
          drift[i] *= (age == 5 ? .45 : .27);
        if (mode == "RPGM")
          drift[i] *= .85;
      }
      if (!c)
        for (auto z : xy[S])
          trace << z.real() << " " << z.imag() << "\n";
      auto output = [&](string name) {
        Result a = run(name);
        cout << seed << "," << c << "," << n << "," << v << "," << mode << ","
             << t << ",";
        save(cout, name, a);
        if (!c && name == "Planner") {
          for (auto &p : {a.route, priorRoute}) {
            trace << p.size();
            for (int i : p)
              trace << " " << i;
            trace << "\n";
          }
        }
      };
      for (string opt : {"Planner", "NoExpiry", "FixedMenu", "ZeroVelocity"}) {
        // The observation horizon and velocity use only historical samples.
        mt19937 rng(124000u * seed + 101u * c + t);
        uniform_real_distribution<double> un(-1, 1);
        bool zero = opt == "ZeroVelocity";
        double uncertainty = (!d || zero) ? 1.
                                          : (mode == "RWP"  ? .32
                                             : mode == "GM" ? .70
                                                            : .55);
        for (int i = 0; i < n; i++) {
          auto x = hist[d][i] + (zero ? 0. : double(age)) * drift[i];
          xy.back()[i] = x;
          for (int s = 0; s < S; s++) {
            double ang = M_PI * un(rng);
            xy[s][i] =
                x + polar(age * v * uncertainty * sqrt(abs(un(rng))), ang);
          }
        }
        predictive = opt != "NoExpiry" && !zero;
        int menu = opt == "FixedMenu"
                       ? 8
                       : clamp(8 + int(v * age / 35) + int(n < 100) * 3, 8, 15);
        prepare(menu);
        // Reserve a two-edge bypass if the predicted cheapest route is fragile.
        int fails = count_if(F[0].begin(), F[0].begin() + S,
                             [](int f) { return f >= 0; });
        reserveFloor = fails >= 8 ? 3 : fails >= 3 ? 2 : 0;
        output(opt);
        if (opt == "Planner") {
          output("BaseBudget");
          output("PlannerNoProbe");
        }
      }
    }
  }
}
