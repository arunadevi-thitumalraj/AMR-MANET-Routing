// Repeat identical layered instances with a nested, risk-expanded path set.
#define main original_main
#include "model.cpp"
#undef main
int main(int argc, char **argv) {
  int seed = atoi(argv[1]);
  gen.seed(97531 + seed);
  uniform_real_distribution<double> u(-1, 1);
  small = true;
  last = 1;
  for (int count : {8, 10, 15, 20, 30})
    for (int num : {10, 25, 50, 100}) {
      n = count;
      S = num;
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
      // Construct the same probe menu as exhaustive enumeration, without
      // building the quadratic full path-to-path repair matrix.
      vector<P> adj(n);
      for (int i = 0; i < n; i++)
        for (int j = i + 1; j < n; j++)
          if (ages[j] == ages[i] + 1 &&
              norm(xy.back()[i] - xy.back()[j]) <= R * R)
            adj[i].push_back(j);
      P walk, ordered;
      paths.clear();
      dfs(adj, 0, walk);
      for (auto &p : paths)
        for (int e : p)
          if (!std::count(ordered.begin(), ordered.end(), e))
            ordered.push_back(e);
      sort(ordered.begin(), ordered.end(),
           [](int a, int b) { return dist(a, S + 1) > dist(b, S + 1); });
      P menu = {-1};
      for (int e : ordered)
        if (menu.size() < 4)
          menu.push_back(e);
      auto start = clock();
      prepare(8);
      probe = menu;
      auto ref = run("AgeOnly");
      int exposed = 0;
      for (int s = 0; s < S; s++)
        if (any_of(F.begin(), F.end(), [&](P &f) { return f[s] >= 0; }))
          exposed++;
      int cap = 8 + int(ceil(7. * exposed / S));
      prepare(cap);
      probe = menu;
      auto extended = run("AgeOnly");
      assert(extended.obj <= ref.obj + 1e-7);
      cout << seed << "," << n << "," << S << "," << paths.size() << ","
           << ref.obj << "," << extended.obj << "," << extended.loss << ","
           << 1000. * (clock() - start) / CLOCKS_PER_SEC << "\n";
    }
}
