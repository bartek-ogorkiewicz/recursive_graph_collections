#include "recursive_graph_collections.h"

#include <sys/types.h>
#include <climits>
#include <string>
#include <regex>
#include <tuple>
#include <map>
#include <unordered_map>
#include <set>
#include <algorithm>

#ifndef LEVEL_MAX
#define LEVEL_MAX 4
#endif

static_assert(LEVEL_MAX > 0, "LEVEL_MAX must be a positive integer.");

namespace {
    using std::string;
    using std::regex;
    using std::regex_match;
    using std::tuple;
    using std::get;
    using std::map;
    using std::unordered_map;
    using std::set;
    using std::multiset;
    using std::max;

    using Level = ssize_t;
    using Levels = multiset<Level>;

    using Node = int;
    using Neighbours = map<Node, Level>;
    using Nodes = map<Node, Neighbours>;
    using AvailableNodes = set<Node>;

    using Graph = tuple<Nodes, Levels, AvailableNodes>;
    using GraphName = string;

    using Collection = map<GraphName, Graph>;
    using CollectionId = long;
    using Collections = unordered_map<CollectionId, Collection>;

    using NodeMapping = unordered_map<Node, Node>;

    constexpr Level MAX_EDGE_LEVEL = static_cast<Level>(LEVEL_MAX) - 1;
    constexpr Level ADDED_EDGE_LEVEL = 0;

    Collections& collections() {
        static Collections c;
        return c;
    }

    // Requires graph to be non-null.
    Nodes& nodes(Graph* graph) {
        return get<Nodes>(*graph);
    }

    // Requires graph to be non-null.
    Levels& levels(Graph* graph) {
        return get<Levels>(*graph);
    }

    // Requires graph to be non-null.
    AvailableNodes& available_nodes(Graph* graph) {
        return get<AvailableNodes>(*graph);
    }

    // Level of a graph is the highest level among its edges, or 0 if it has none.
    // Requires graph to be non-null.
    Level graph_level(Graph* graph) {
        return levels(graph).empty() ? 0 : *levels(graph).rbegin();
    }

    bool is_graph_name_valid(char const *name) {
        static const regex REGEX_GRAPH_NAME("[A-Za-z0-9_]+");
        return name && regex_match(name, REGEX_GRAPH_NAME);
    }

    Collection* find_collection(CollectionId id) {
        auto it = collections().find(id);
        return it != collections().end() ? &it->second : nullptr;
    }

    Graph* find_graph(Collection *collection, char const *name) {
        if (!name || !collection) {
            return nullptr;
        }
        auto it = collection->find(name);
        return it != collection->end() ? &it->second : nullptr;
    }

    Graph* find_graph(CollectionId id, char const *name) {
        Collection *collection = find_collection(id);
        return find_graph(collection, name);
    }

    Neighbours* find_node(Graph *graph, Node node) {
        if (!graph) {
            return nullptr;
        }
        auto it = nodes(graph).find(node);
        return it != nodes(graph).end() ? &it->second : nullptr;
    }

    Neighbours* find_node(CollectionId id, char const *name, Node node) {
        Graph* graph = find_graph(id, name);
        return find_node(graph, node);
    }

    // Requires graph to be non-null.
    Node add_node(Graph *graph) {
        Node new_node;
        if (!available_nodes(graph).empty()) {
            auto it = available_nodes(graph).begin();
            new_node = *it;
            available_nodes(graph).erase(it);
        }
        else if (!nodes(graph).empty()) {
            new_node = nodes(graph).rbegin()->first + 1;
        }
        else {
            new_node = 0;
        }
        nodes(graph).try_emplace(new_node);
        return new_node;
    }

    bool add_edge(Graph *graph, Node x, Node y, Level level) {
        Neighbours *neighbours_x = find_node(graph, x);
        Neighbours *neighbours_y = find_node(graph, y);
        if (!neighbours_x || !neighbours_y || x == y) {
            return false;
        }

        if (!neighbours_x->try_emplace(y, level).second) {
            return false;
        }
        neighbours_y->try_emplace(x, level);
        levels(graph).insert(level);
        return true;
    }

    bool remove_edge(Graph *graph, Node x, Node y) {
        Neighbours *neighbours_x = find_node(graph, x);
        Neighbours *neighbours_y = find_node(graph, y);
        if (!neighbours_x || !neighbours_y) {
            return false;
        }

        auto it = neighbours_x->find(y);
        if (it == neighbours_x->end()) {
            return false;
        }

        levels(graph).erase(levels(graph).find(it->second));
        neighbours_x->erase(it);
        neighbours_y->erase(x);
        return true;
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
        collections().try_emplace(collection_id);
        return collection_id;
    }

    void rgc_delete_collection(long id) {
        collections().erase(id);
    }

    // Graphs
    bool rgc_new_graph(long id, char const *name, int n) {
        Collection *collection = find_collection(id);
        if (!collection || !is_graph_name_valid(name) || n < 0) {
            return false;
        }

        auto [it, inserted] = collection->try_emplace(name);
        if (!inserted) {
            return false;
        }

        Graph *graph = &it->second;
        for (Node i = 0; i < n; i++) {
            nodes(graph).try_emplace(nodes(graph).end(), i);
        }
        return true;
    }

    void rgc_delete_graph(long id, char const *name) {
        Collection *collection = find_collection(id);
        if (collection && name) {
            collection->erase(name);
        }
    }

    // Nodes
    int rgc_graph_new_node(long id, char const *name) {
        Graph *graph = find_graph(id, name);
        if (!graph || nodes(graph).size() == INT_MAX) {
            return -1;
        }
        return add_node(graph);
    }

    bool rgc_graph_delete_node(long id, char const *name, int x) {
        Graph *graph = find_graph(id, name);
        Neighbours *neighbours = find_node(graph, x);
        if (!neighbours) {
            return false;
        }

        for (auto& [neighbour, level] : *neighbours) {
            nodes(graph)[neighbour].erase(x);
            levels(graph).erase(levels(graph).find(level));
        }

        nodes(graph).erase(x);
        if (nodes(graph).empty()) {
            available_nodes(graph).clear();
        }
        else if (nodes(graph).rbegin()->first < x) {
            Node new_max_node = nodes(graph).rbegin()->first;
            available_nodes(graph).erase(available_nodes(graph).upper_bound(new_max_node),
                                         available_nodes(graph).end());
        }
        else {
            available_nodes(graph).insert(x);
        }
        return true;
    }

    // Edges
    bool rgc_graph_add_edge(long id, char const *name, int x, int y) {
        return add_edge(find_graph(id, name), x, y, ADDED_EDGE_LEVEL);
    }

    bool rgc_graph_delete_edge(long id, char const *name, int x, int y) {
        return remove_edge(find_graph(id, name), x, y);
    }

    // Traversal of graphs, nodes and edges
    char const *rgc_first_graph(long id) {
        Collection *collection = find_collection(id);
        if (!collection || collection->empty()) {
            return nullptr;
        }
        return collection->begin()->first.c_str();
    }

    char const *rgc_next_graph(long id, char const *name) {
        Collection *collection = find_collection(id);
        if (!collection || !name) {
            return nullptr;
        }

        if (!(*collection).contains(name)) {
            return nullptr;
        }

        auto it = collection->upper_bound(name);
        return it != collection->end() ? it->first.c_str() : nullptr;
    }

    int rgc_first_node(long id, char const *name) {
        Graph *graph = find_graph(id, name);
        if (!graph || nodes(graph).empty()) {
            return -1;
        }
        return nodes(graph).begin()->first;
    }

    int rgc_next_node(long id, char const *name, int x) {
        Graph *graph = find_graph(id, name);
        if (!graph) {
            return -1;
        }

        auto it = nodes(graph).upper_bound(x);
        return it != nodes(graph).end() ? it->first : -1;
    }

    int rgc_first_edge(long id, char const *name, int x) {
        Neighbours *neighbours_x = find_node(id, name, x);
        if (!neighbours_x || neighbours_x->empty()) {
            return -1;
        }
        return neighbours_x->begin()->first;
    }

    int rgc_next_edge(long id, char const *name, int x, int y) {
        Neighbours *neighbours_x = find_node(id, name, x);
        if (!neighbours_x) {
            return -1;
        }

        auto it = neighbours_x->upper_bound(y);
        return it != neighbours_x->end() ? it->first : -1;
    }

    // Replacing an edge with a graph
    bool rgc_replace_edge(long id, char const *result_name,
                          char const *recipient_name, int w_1, int w_2,
                          char const *donor_name, int v_1, int v_2) {
        Collection *collection = find_collection(id);
        if (!collection) {
            return false;
        }

        if (!is_graph_name_valid(result_name) ||
            find_graph(collection, result_name)) {
            return false;
        }

        Graph *recipient = find_graph(collection, recipient_name);
        Graph *donor = find_graph(collection, donor_name);
        if (!recipient || !donor) {
            return false;
        }

        Neighbours *recipient_w_1 = find_node(recipient, w_1);
        if (!recipient_w_1) {
            return false;
        }
        auto edge = recipient_w_1->find(w_2);
        if (edge == recipient_w_1->end()) {
            return false;
        }

        Neighbours *donor_v_1 = find_node(donor, v_1);
        Neighbours *donor_v_2 = find_node(donor, v_2);
        if (!donor_v_1 || !donor_v_2 || v_1 == v_2) {
            return false;
        }

        // Level of the graph will not change if the donor graph has no edges.
        Level new_level = max(graph_level(donor), edge->second) + 1;
        if (!levels(donor).empty() && new_level > MAX_EDGE_LEVEL) {
            return false;
        }

        if (nodes(recipient).size() + nodes(donor).size() - 2 >
            static_cast<size_t>(INT_MAX)) {
            return false;
        }

        auto [it, inserted] = collection->try_emplace(result_name, *recipient);
        Graph *result = &it->second;

        remove_edge(result, w_1, w_2);

        NodeMapping donor_to_result;
        donor_to_result.try_emplace(v_1, w_1);
        donor_to_result.try_emplace(v_2, w_2);
        for (auto const& [donor_node, donor_neighbours] : nodes(donor)) {
            if (donor_node == v_1 || donor_node == v_2) {
                continue;
            }
            donor_to_result.try_emplace(donor_node, add_node(result));
        }

        for (auto const& [donor_node, donor_neighbours] : nodes(donor)) {
            for (auto const& [donor_neighbour, donor_level] : donor_neighbours) {
                if (donor_node > donor_neighbour) {
                    continue;
                }
                add_edge(result, donor_to_result.find(donor_node)->second,
                         donor_to_result.find(donor_neighbour)->second,
                         new_level);
            }
        }

        return true;
    }

    // Levels
    ssize_t rgc_edge_level(long id, char const *name, int x, int y) {
        Neighbours *neighbours_x = find_node(id, name, x);
        if (!neighbours_x) {
            return -1;
        }

        auto it = neighbours_x->find(y);
        return it != neighbours_x->end() ? it->second : -1;
    }

    ssize_t rgc_graph_level(long id, char const *name) {
        Graph *graph = find_graph(id, name);
        if (!graph) {
            return -1;
        }
        return graph_level(graph);
    }

    ssize_t rgc_max_level() {
        return MAX_EDGE_LEVEL;
    }

    // Counts
    ssize_t rgc_count_nodes(long id, char const *name) {
        Graph *graph = find_graph(id, name);
        if (!graph) {
            return -1;
        }
        return nodes(graph).size();
    }

    ssize_t rgc_count_edges(long id, char const *name) {
        Graph *graph = find_graph(id, name);
        if (!graph) {
            return -1;
        }
        return levels(graph).size();
    }

    ssize_t rgc_size(long id) {
        Collection *collection = find_collection(id);
        if (!collection) {
            return -1;
        }
        return collection->size();
    }
}
