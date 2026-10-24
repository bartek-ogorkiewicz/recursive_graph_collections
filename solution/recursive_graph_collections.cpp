#include "recursive_graph_collections.h"

#include <sys/types.h>
#include <climits>
#include <string>
#include <regex>
#include <tuple>
#include <map>
#include <unordered_map>
#include <set>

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

    constexpr Level MAX_EDGE_LEVEL = static_cast<Level>(LEVEL_MAX) - 1;

    Collections& collections() {
        static Collections c;
        return c;
    }

    Nodes& nodes(Graph* graph) {
        return get<Nodes>(*graph);
    }

    Levels& levels(Graph* graph) {
        return get<Levels>(*graph);
    }

    AvailableNodes& available_nodes(Graph* graph) {
        return get<AvailableNodes>(*graph);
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
        Node new_node;
        if (!available_nodes(graph).empty()) {
            new_node = *available_nodes(graph).begin();
            available_nodes(graph).erase(available_nodes(graph).begin());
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
        Graph *graph = find_graph(id, name);
        Neighbours *neighbours_x = find_node(graph, x);
        Neighbours *neighbours_y = find_node(graph, y);
        if (!neighbours_x || !neighbours_y || x == y) {
            return false;
        }

        if (!neighbours_x->try_emplace(y, 0).second) {
            return false;
        }
        neighbours_y->try_emplace(x, 0);
        levels(graph).insert(0);
        return true;
    }

    bool rgc_graph_delete_edge(long id, char const *name, int x, int y) {
        Graph *graph = find_graph(id, name);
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
        return levels(graph).empty() ? 0 : *(levels(graph).rbegin());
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
