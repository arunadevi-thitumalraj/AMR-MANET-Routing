#define main model_entry
#include "model.cpp"
#undef main
int main() {
  small = true;
  last = 1;
  n = 8;
  S = 10;
  ages = {0, 1, 1, 2, 2, 3, 3, 4};
  for (int seed = 1; seed <= 30; seed++) {
    gen.seed(97531 + seed);
    uniform_real_distribution<double> u(-1, 1);
    xy.assign(S + 2, X(n));
    for (int i = 0; i < n; i++)
      xy.back()[i] = {ages[i] * 175., u(gen) * 80};
    for (int s = 0; s <= S; s++)
      for (int i = 0; i < n; i++)
        xy[s][i] = xy.back()[i] + complex<double>(u(gen) * 35, u(gen) * 35);
    prepare(0);
    cout << setprecision(15) << run("AgeOnly").obj << " " << paths.size() << " "
         << probe.size() << "\n";
    for (auto &p : paths) {
      for (int e : p)
        cout << e << " ";
      cout << "\n";
    }
    for (int s = 0; s < S; s++) {
      cout << oracle[s];
      for (int b : probe)
        cout << " " << (b >= 0 && dist(b, s) > R);
      for (int i = 0; i < int(paths.size()); i++)
        cout << " " << F[i][s] << " " << C[i][s];
      cout << "\n";
    }
  }
}
