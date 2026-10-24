#include "recursive_graph_collections.h"

#include <sys/types.h>
#include <climits>
#include <string>
#include <utility>
#include <map>
#include <unordered_map>
#include <set>

#ifndef LEVEL_MAX
#define LEVEL_MAX 4
#endif

static_assert(LEVEL_MAX > 0, "LEVEL_MAX must be a positive integer.");

namespace {
    using std::string;
    using std::pair;
    using std::map;
    using std::unordered_map;
    using std::multiset;

    using Level = ssize_t;
    using Levels = multiset<Level>;

    using Node = int;
    using Neighbors = map<Node, Level>;
    using Nodes = map<Node, Neighbors>;

    using Graph = pair<Nodes, Levels>;
    using GraphName = string;

    using Collection = map<GraphName, Graph>;
    using CollectionId = long;
    using Collections = unordered_map<CollectionId, Collection>;

    constexpr Level MAX_EDGE_LEVEL = static_cast<Level>(LEVEL_MAX) - 1;

    Collections& collections() {
        static Collections c;
        return c;
    }
}

namespace cxx {
    // Collections
    long rgc_new_collection() {
        static CollectionId collection_id = -1;
        if (collection_id == LONG_MAX) {
            return -1;
        }
        collection_id++;
        collections().emplace(collection_id, Collection());
        return collection_id;
    }

    void rgc_delete_collection(long id) {

    }

    // Graphs
    bool rgc_new_graph(long id, char const *name, int n) {

    }

    void rgc_delete_graph(long id, char const *name) {

    }

    // Nodes
    int rgc_graph_new_node(long id, char const *name) {

    }

    bool rgc_graph_delete_node(long id, char const *name, int x) {

    }

    // Edges
    bool rgc_graph_add_edge(long id, char const *name, int x, int y) {

    }

    bool rgc_graph_delete_edge(long id, char const *name, int x, int y) {

    }

    // Traversal of graphs, nodes and edges
    char const *rgc_first_graph(long id) {

    }

    char const *rgc_next_graph(long id, char const *name) {

    }

    int rgc_first_node(long id, char const *name) {

    }

    int rgc_next_node(long id, char const *name, int x) {

    }

    int rgc_first_edge(long id, char const *name, int x) {

    }

    int rgc_next_edge(long id, char const *name, int x, int y) {

    }

    // Replacing an edge with a graph
    bool rgc_replace_edge(long id, char const *result_name,
                          char const *recipient_name, int w_1, int w_2,
                          char const *donor_name, int v_1, int v_2) {

    }

    // Levels
    ssize_t rgc_edge_level(long id, char const *name, int x, int y) {

    }

    ssize_t rgc_graph_level(long id, char const *name) {

    }

    ssize_t rgc_max_level() {
        return MAX_EDGE_LEVEL;
    }

    // Counts
    ssize_t rgc_count_nodes(long id, char const *name) {

    }

    ssize_t rgc_count_edges(long id, char const *name) {

    }

    ssize_t rgc_size(long id) {

    }
}
