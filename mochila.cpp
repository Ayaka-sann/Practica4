#include <iostream>
#include <vector>
#include <algorithm>
#include <chrono>
#include <cstdlib>
using namespace std;
using Reloj = chrono::steady_clock;

int mochilaIngenua(const vector<int>& w, const vector<int>& v, int i, int c) {
    if (i == 0 || c == 0) return 0;
    int sinTomar = mochilaIngenua(w, v, i - 1, c);
    if (w[i - 1] > c) return sinTomar;
    int tomando = v[i - 1] + mochilaIngenua(w, v, i - 1, c - w[i - 1]);
    return max(sinTomar, tomando);
}

int mochilaMemo(const vector<int>& w, const vector<int>& v, int i, int c, vector<vector<int>>& memo) {
    if (i == 0 || c == 0) return 0;
    int& r = memo[i][c];
    if (r != -1) return r;
    int sinTomar = mochilaMemo(w, v, i - 1, c, memo);
    if (w[i - 1] > c) return r = sinTomar;
    int tomando = v[i - 1] + mochilaMemo(w, v, i - 1, c - w[i - 1], memo);
    return r = max(sinTomar, tomando);
}

int mochilaTab(const vector<int>& w, const vector<int>& v, int capacidad, vector<int>& elegidos) {
    int n = w.size();
    vector<vector<int>> dp(n + 1, vector<int>(capacidad + 1, 0));
    for (int i = 1; i <= n; i++) {
        for (int c = 0; c <= capacidad; c++) {
            dp[i][c] = dp[i - 1][c];
            if (w[i - 1] <= c) dp[i][c] = max(dp[i][c], v[i - 1] + dp[i - 1][c - w[i - 1]]);
        }
    }
    elegidos.clear();
    int c = capacidad;
    for (int i = n; i >= 1; i--) {
        if (dp[i][c] != dp[i - 1][c]) {
            elegidos.push_back(i);
            c -= w[i - 1];
        }
    }
    reverse(elegidos.begin(), elegidos.end());
    return dp[n][capacidad];
}

double medir(auto f) {
    auto t0 = Reloj::now();
    f();
    return chrono::duration<double, milli>(Reloj::now() - t0).count();
}

int main() {
    vector<int> w = {1, 3, 4, 5}, v = {1, 4, 5, 7};
    int cap = 7, n = w.size();
    vector<vector<int>> memo(n + 1, vector<int>(cap + 1, -1));
    vector<int> elegidos;
    cout << "Ingenua: " << mochilaIngenua(w, v, n, cap) << "\n";
    cout << "Memoizacion: " << mochilaMemo(w, v, n, cap, memo) << "\n";
    cout << "Tabulacion: " << mochilaTab(w, v, cap, elegidos) << "\n";
    cout << "Objetos elegidos:";
    for (int i : elegidos) cout << " " << i << "(peso " << w[i - 1] << ", valor " << v[i - 1] << ")";
    cout << "\n";

    srand(7);
    for (int m : {20, 24, 28}) {
        vector<int> W(m), V(m);
        for (int i = 0; i < m; i++) { W[i] = rand() % 20 + 1; V[i] = rand() % 50 + 1; }
        int C = 5 * m;
        vector<vector<int>> M(m + 1, vector<int>(C + 1, -1));
        vector<int> e;
        int a = 0, b = 0, c = 0;
        double t1 = medir([&] { a = mochilaIngenua(W, V, m, C); });
        double t2 = medir([&] { b = mochilaMemo(W, V, m, C, M); });
        double t3 = medir([&] { c = mochilaTab(W, V, C, e); });
        cout << "n=" << m << " capacidad=" << C << " valor=" << a << "/" << b << "/" << c
             << " ingenua=" << t1 << " ms memo=" << t2 << " ms tab=" << t3 << " ms\n";
    }
}
