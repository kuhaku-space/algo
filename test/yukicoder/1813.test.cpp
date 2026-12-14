// competitive-verifier: PROBLEM https://yukicoder.me/problems/no/1813
#include <algorithm>
#include <iostream>
#include "graph/contract.hpp"
#include "graph/edge_input.hpp"
#include "graph/graph.hpp"
#include "graph/strongly_connected_components.hpp"

int main(void) {
    int n, m;
    std::cin >> n >> m;
    auto g = EdgeInput<void>(m).to_directed<ListGraph>(n);
    auto dag = contract(g, strongly_connected_components(g));
    if (dag.size() == 1) {
        std::cout << 0 << '\n';
        return 0;
    }
    auto in = dag.in_degrees(), out = dag.out_degrees();
    int sources = std::count(in.begin(), in.end(), 0);
    int sinks = std::count(out.begin(), out.end(), 0);
    std::cout << std::max(sources, sinks) << '\n';

    return 0;
}
