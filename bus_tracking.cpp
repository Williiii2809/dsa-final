#include <chrono>
#include <iomanip>
#include <iostream>
#include <list>
#include <unordered_map>
#include <vector>

using namespace std;
using Clock = chrono::high_resolution_clock;

struct Bus {
    int id;
    double last_report;
};

int main() {
    const int N = 64000;
    const int SILENT_K = 5;
    const double NOW = 1000.0;
    const double TIMEOUT = 120.0;
    const int TARGET_ID = 32000;

    vector<Bus> list_db;
    unordered_map<int, Bus> map_db;
    list<pair<int, double>> order_list;
    unordered_map<int, list<pair<int, double>>::iterator> order_map;

    for (int i = 0; i < N; ++i) {
        double rep = (i < SILENT_K) ? (NOW - 150.0) : (NOW - 10.0);
        list_db.push_back({i, rep});
        map_db[i] = {i, rep};
        order_list.push_back({i, rep});
        order_map[i] = prev(order_list.end());
    }

    cout << "========================================\n";
    cout << "Buses (n): " << N << " | Silent (k): " << SILENT_K << "\n";
    cout << "Target PING ID: " << TARGET_ID << "\n";
    cout << "========================================\n\n";

    // 1. List (Linear Scan)
    long long list_ping_ops = 0, list_det_ops = 0;
    auto t0 = Clock::now();
    for (auto& b : list_db) { list_ping_ops++; if (b.id == TARGET_ID) { b.last_report = NOW; break; } }
    auto t1 = Clock::now();
    int found1 = 0;
    auto t2 = Clock::now();
    for (auto& b : list_db) { list_det_ops++; if (NOW - b.last_report > TIMEOUT) found1++; }
    auto t3 = Clock::now();
    long long list_ping_ns = max(1LL, (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
    long long list_det_ns = max(1LL, (long long)chrono::duration_cast<chrono::nanoseconds>(t3 - t2).count());

    cout << "1. List (Linear Scan)\n";
    cout << "   PING   -> Ops: " << list_ping_ops << " | Time: " << list_ping_ns << " ns\n";
    cout << "   DETECT -> Ops: " << list_det_ops << " (" << found1 << " found) | Time: " << list_det_ns << " ns\n\n";

    // 2. Hash Map
    long long map_ping_ops = 0, map_det_ops = 0;
    t0 = Clock::now();
    map_ping_ops++;
    map_db[TARGET_ID].last_report = NOW;
    t1 = Clock::now();
    int found2 = 0;
    t2 = Clock::now();
    for (auto& kv : map_db) { map_det_ops++; if (NOW - kv.second.last_report > TIMEOUT) found2++; }
    t3 = Clock::now();
    long long map_ping_ns = max(1LL, (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
    long long map_det_ns = max(1LL, (long long)chrono::duration_cast<chrono::nanoseconds>(t3 - t2).count());

    cout << "2. Hash Map\n";
    cout << "   PING   -> Ops: " << map_ping_ops << " | Time: " << map_ping_ns << " ns\n";
    cout << "   DETECT -> Ops: " << map_det_ops << " (" << found2 << " found) | Time: " << map_det_ns << " ns\n\n";

    // 3. Hash Map + Ordered List
    long long ord_ping_ops = 0, ord_det_ops = 0;
    t0 = Clock::now();
    ord_ping_ops += 2; // 1 probe + 1 move to end
    order_map[TARGET_ID]->second = NOW;
    order_list.splice(order_list.end(), order_list, order_map[TARGET_ID]);
    t1 = Clock::now();
    int found3 = 0;
    t2 = Clock::now();
    for (auto it = order_list.begin(); it != order_list.end(); ++it) {
        ord_det_ops++;
        if (NOW - it->second > TIMEOUT) found3++;
        else break;
    }
    t3 = Clock::now();
    long long ord_ping_ns = max(1LL, (long long)chrono::duration_cast<chrono::nanoseconds>(t1 - t0).count());
    long long ord_det_ns = max(1LL, (long long)chrono::duration_cast<chrono::nanoseconds>(t3 - t2).count());

    cout << "3. Hash Map + Ordered List\n";
    cout << "   PING   -> Ops: " << ord_ping_ops << " | Time: " << ord_ping_ns << " ns\n";
    cout << "   DETECT -> Ops: " << ord_det_ops << " (" << found3 << " found) | Time: " << ord_det_ns << " ns\n\n";

    // 4. Comparison Summary
    cout << "========================================\n";
    cout << "Algorithm Comparison Summary (n = " << N << ")\n";
    cout << "========================================\n";
    cout << fixed << setprecision(1);
    cout << "PING   : Hash Map is " << (double)list_ping_ns / map_ping_ns << "x faster than List ("
         << map_ping_ops << " vs " << list_ping_ops << " ops)\n";
    cout << "         Ordered List is " << (double)list_ping_ns / ord_ping_ns << "x faster than List ("
         << ord_ping_ops << " vs " << list_ping_ops << " ops)\n";
    cout << "DETECT : Ordered List is " << (double)list_det_ns / ord_det_ns << "x faster than List ("
         << ord_det_ops << " vs " << list_det_ops << " ops)\n";
    cout << "         Ordered List is " << (double)map_det_ns / ord_det_ns << "x faster than Hash Map ("
         << ord_det_ops << " vs " << map_det_ops << " ops)\n";
    cout << "Winner : Hash Map + Ordered List -> O(1) PING, O(k+1) DETECT\n";

    return 0;
}
