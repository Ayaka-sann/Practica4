#include <iostream>
#include <vector>
#include <algorithm>
#include <climits>
#include <chrono>
using namespace std;
using Reloj = chrono::steady_clock;
const long long INF = LLONG_MAX / 4;

long long minMonedasIngenua(const vector<int>& m, int monto) {
    if (monto == 0) return 0;
    long long mejor = INF;
    for (int c : m) {
        if (c <= monto) mejor = min(mejor, 1 + minMonedasIngenua(m, monto - c));
    }
    return mejor;
}

long long minMonedasMemo(const vector<int>& m, int monto, vector<long long>& memo) {
    if (monto == 0) return 0;
    if (memo[monto] != -1) return memo[monto];
    long long mejor = INF;
    for (int c : m) {
        if (c <= monto) mejor = min(mejor, 1 + minMonedasMemo(m, monto - c, memo));
    }
    return memo[monto] = mejor;
}

long long minMonedasTab(const vector<int>& m, int monto) {
    vector<long long> dp(monto + 1, INF);
    dp[0] = 0;
    for (int a = 1; a <= monto; a++) {
        for (int c : m) {
            if (c <= a) dp[a] = min(dp[a], 1 + dp[a - c]);
        }
    }
    return dp[monto];
}

long long formasIngenua(const vector<int>& m, int i, int monto) {
    if (monto == 0) return 1;
    if (monto < 0 || i == 0) return 0;
    return formasIngenua(m, i - 1, monto) + formasIngenua(m, i, monto - m[i - 1]);
}

long long formasMemo(const vector<int>& m, int i, int monto, vector<vector<long long>>& memo) {
    if (monto == 0) return 1;
    if (monto < 0 || i == 0) return 0;
    long long& r = memo[i][monto];
    if (r != -1) return r;
    return r = formasMemo(m, i - 1, monto, memo) + formasMemo(m, i, monto - m[i - 1], memo);
}

long long formasTab(const vector<int>& m, int monto) {
    vector<long long> dp(monto + 1, 0);
    dp[0] = 1;
    for (int c : m) {
        for (int a = c; a <= monto; a++) dp[a] += dp[a - c];
    }
    return dp[monto];
}

double medir(auto f) {
    auto t0 = Reloj::now();
    f();
    return chrono::duration<double, milli>(Reloj::now() - t0).count();
}

int main() {
    vector<int> m = {1, 2, 5};
    int monto = 11, n = m.size();
    vector<long long> memoMin(monto + 1, -1);
    vector<vector<long long>> memoFormas(n + 1, vector<long long>(monto + 1, -1));
    cout << "Minimo de monedas: " << minMonedasIngenua(m, monto) << " / "
         << minMonedasMemo(m, monto, memoMin) << " / " << minMonedasTab(m, monto) << "\n";
    cout << "Numero de formas: " << formasIngenua(m, n, monto) << " / "
         << formasMemo(m, n, monto, memoFormas) << " / " << formasTab(m, monto) << "\n";

    for (int a : {20, 28, 36}) {
        vector<long long> mm(a + 1, -1);
        vector<vector<long long>> mf(n + 1, vector<long long>(a + 1, -1));
        long long x = 0, y = 0, z = 0;
        double t1 = medir([&] { x = minMonedasIngenua(m, a); });
        double t2 = medir([&] { y = minMonedasMemo(m, a, mm); });
        double t3 = medir([&] { z = minMonedasTab(m, a); });
        cout << "minimo monto=" << a << " resultado=" << x << "/" << y << "/" << z
             << " ingenua=" << t1 << " ms memo=" << t2 << " ms tab=" << t3 << " ms\n";
        double f1 = medir([&] { x = formasIngenua(m, n, a); });
        double f2 = medir([&] { y = formasMemo(m, n, a, mf); });
        double f3 = medir([&] { z = formasTab(m, a); });
        cout << "formas monto=" << a << " resultado=" << x << "/" << y << "/" << z
             << " ingenua=" << f1 << " ms memo=" << f2 << " ms tab=" << f3 << " ms\n";
    }
}
