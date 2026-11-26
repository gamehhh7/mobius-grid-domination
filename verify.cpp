// Exact min-plus certificates for ordinary 2-domination on reflected strips.
// Build: g++ -std=c++17 -O3 verify.cpp -o verify
#include <algorithm>
#include <cstdint>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using State = std::pair<int,int>; // chosen mask, mask needing its right neighbor
using Cost = int16_t;
using Matrix = std::vector<Cost>;
constexpr Cost inf = 20000;
int weight(int mask) {
    int count = 0;
    while (mask) { mask &= mask - 1; ++count; }
    return count;
}
int reflect(int mask, int width) {
    int reflected = 0;
    for (int i = 0; i < width; ++i)
        reflected |= ((mask >> i) & 1) << (width - 1 - i);
    return reflected;
}
// Return -1 when a vertex needs more than one future neighbor.
int deficit(int left, int chosen, int width) {
    int missing = 0;
    for (int i = 0; i < width; ++i) {
        if (chosen & (1 << i)) continue;
        int count = ((left >> i) & 1) + ((chosen >> (i+1)) & 1);
        if (i > 0) count += (chosen >> (i-1)) & 1;
        if (count == 0) return -1;
        if (count == 1) missing |= 1 << i;
    }
    return missing;
}
struct Graph {
    std::vector<State> states;
    std::map<State,int> index;
    std::vector<std::vector<int>> predecessors;
    std::vector<int> reversed;
    std::vector<int> costs;
    explicit Graph(int width, const std::string &type) {
        if (type != "binary") {
            make_labelled(width,type);
            return;
        }
        int limit = 1 << width;
        for (int a = 0; a < limit; ++a)
            for (int b = 0; b < limit; ++b) {
                int d = deficit(a,b,width);
                if (d >= 0) index.emplace(State{b,d},0);
            }
        for (auto &entry : index) {
            entry.second = static_cast<int>(states.size());
            states.push_back(entry.first);
        }
        predecessors.resize(states.size());
        for (size_t s = 0; s < states.size(); ++s) {
            auto [b,d] = states[s];
            reversed.push_back(index.at({reflect(b,width), reflect(d,width)}));
            costs.push_back(weight(b));
            for (int c = 0; c < limit; ++c) {
                if ((c & d) != d) continue;
                int e = deficit(b,c,width);
                if (e >= 0) predecessors[index.at({c,e})].push_back(s);
            }
        }
    }
    // Two bits encode one vertex label (or one unmet neighborhood demand).
    void make_labelled(int width, const std::string &type) {
        bool weak = type == "weak";
        bool rainbow = type == "rainbow";
        int limit = 1 << (2*width);
        std::vector<int> columns, reversed_col(limit), cost(limit);
        for (int col = 0; col < limit; ++col) {
            bool allowed = true;
            for (int i = 0; i < width; ++i) {
                int x = (col >> (2*i)) & 3;
                if (x == 3 && !rainbow) allowed = false;
                reversed_col[col] |= x << (2*(width-1-i));
                cost[col] += weak ? x : weight(x);
            }
            if (allowed) columns.push_back(col);
        }
        std::vector<std::vector<int>> need(limit,std::vector<int>(limit,-1));
        for (int a : columns) for (int c : columns) {
            int required = 0;
            for (int i = 0; i < width; ++i) {
                if ((c >> (2*i)) & 3) continue;
                int left = (a >> (2*i)) & 3;
                int up = i ? ((c >> (2*i-2)) & 3) : 0;
                int down = (c >> (2*i+2)) & 3;
                int d = weak ? std::max(0,2-left-up-down) : (3 & ~(left|up|down));
                if (!weak && !rainbow && d == 3) { required = -1; break; }
                required |= d << (2*i);
            }
            need[a][c] = required;
            if (required >= 0) index.emplace(State{c,required},0);
        }
        for (auto &entry : index) {
            entry.second = static_cast<int>(states.size());
            states.push_back(entry.first);
        }
        predecessors.resize(states.size());
        for (size_t s = 0; s < states.size(); ++s) {
            auto [a,d] = states[s];
            reversed.push_back(index.at({reversed_col[a],reversed_col[d]}));
            costs.push_back(cost[a]);
            for (int c : columns) {
                if (need[a][c] < 0) continue;
                if (!weak && (d & c) != d) continue;
                if (weak) {
                    bool enough = true;
                    for (int i = 0; i < width; ++i)
                        if (((c >> (2*i)) & 3) < ((d >> (2*i)) & 3)) enough = false;
                    if (!enough) continue;
                }
                predecessors[index.at({c,need[a][c]})].push_back(s);
            }
        }
    }
};
// Rows are targets and columns are origins. Inf plus an edge is inf.
Matrix next_power(const Graph &g, const Matrix &current) {
    int size = g.states.size();
    Matrix next(size*size,inf);
    for (int t = 0; t < size; ++t) {
        Cost *dest = next.data() + t*size;
        for (int p : g.predecessors[t]) {
            const Cost *src = current.data() + p*size;
            for (int s = 0; s < size; ++s) dest[s] = std::min(dest[s],src[s]);
        }
        for (int s = 0; s < size; ++s) if (dest[s] != inf) dest[s] += g.costs[t];
    }
    return next;
}
bool shifted_equal(const Matrix &older, const Matrix &newer, int gain) {
    for (size_t i = 0; i < older.size(); ++i) {
        int expected = older[i] == inf ? inf : older[i]+gain;
        if (newer[i] != expected) return false;
    }
    return true;
}
void calculate(int width, int period, int gain, int max_steps, const std::string &type) {
    Graph g(width,type);
    int size = g.states.size();
    Matrix current(size*size, inf);
    for (int i = 0; i < size; ++i) current[i*size+i] = 0;
    std::vector<Matrix> recent(period);
    int edges = 0;
    for (const auto &pred : g.predecessors) edges += pred.size();
    std::cout << "width " << width << " states " << size << " arcs " << edges << "\n";
    for (int n = 0; n <= max_steps; ++n) {
        if (n >= 3) {
            int twisted = inf, cylinder = inf;
            for (int s = 0; s < size; ++s) {
                twisted = std::min(twisted,int(current[g.reversed[s]*size+s]));
                cylinder = std::min(cylinder,int(current[s*size+s]));
            }
            std::cout << n << " " << twisted << " " << cylinder << "\n";
        }
        if (n >= period && shifted_equal(recent[n%period],current,gain)) {
            std::cout << "identity k=" << n-period << " p=" << period
                      << " gain=" << gain << "\n";
            return;
        }
        Matrix next = next_power(g,current);
        recent[n%period] = std::move(current);
        current = std::move(next);
    }
    throw std::runtime_error("No matrix identity in this range");
}
int main(int argc, char** argv) {
    if (argc < 5 || argc > 6) { std::cerr << "Usage: verify width period gain steps [binary|weak|rainbow|singleton]\n";return 1; }
    std::string type = argc == 6 ? argv[5] : "binary";
    int m=std::stoi(argv[1]), p=std::stoi(argv[2]), gain=std::stoi(argv[3]), end=std::stoi(argv[4]);
    if(m<2 || m>10 || p<1 || p>40 || end<3 || end>200 || gain<1 || gain>100) return 1;
    if (type != "binary" && (m != 4 || (type != "weak" && type != "rainbow" && type != "singleton"))) return 1;
    calculate(m,p,gain,end,type);
}
