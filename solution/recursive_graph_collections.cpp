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

    // Signed, so that it matches ssize_t returned by the interface.
    using Level = ssize_t;
    // Levels of all edges of a graph, one element per edge.
    using Levels = multiset<Level>;

    using Node = int;
    // Neighbour of a node -> level of the edge between them.
    // Every edge is stored at both of its ends.
    using Neighbours = map<Node, Level>;
    using Nodes = map<Node, Neighbours>;
    // Numbers smaller than the largest node number that are not used by any
    // node. Allows finding the smallest free number without scanning.
    using AvailableNodes = set<Node>;

    using Graph = tuple<Nodes, Levels, AvailableNodes>;
    using GraphName = string;

    // Graphs ordered lexicographically by name, as required by the traversal.
    using Collection = map<GraphName, Graph>;
    using CollectionId = long;
    using Collections = unordered_map<CollectionId, Collection>;

    // Node of the donor -> corresponding node of the result of replacement.
    using NodeMapping = unordered_map<Node, Node>;

    // Edge levels are numbered from 0 to LEVEL_MAX - 1.
    constexpr Level MAX_EDGE_LEVEL = static_cast<Level>(LEVEL_MAX) - 1;
    constexpr Level ADDED_EDGE_LEVEL = 0;
    constexpr Level EMPTY_GRAPH_LEVEL = 0;
    constexpr Node FIRST_NODE = 0;

    // All data of the module. Created on first use, so that it is ready even
    // when the module is called during initialization of global objects of
    // other translation units (static initialization order fiasco).
    Collections &collections() {
        static Collections all_collections;
        return all_collections;
    }

    // Accessors to the parts of a graph. Require graph to be non-null.
    Nodes &nodes(Graph *graph) {
        return get<Nodes>(*graph);
    }

    Levels &levels(Graph *graph) {
        return get<Levels>(*graph);
    }

    AvailableNodes &available_nodes(Graph *graph) {
        return get<AvailableNodes>(*graph);
    }

    // Highest level among the edges of the graph, or EMPTY_GRAPH_LEVEL if it
    // has no edges. Requires graph to be non-null.
    Level graph_level(Graph *graph) {
        return levels(graph).empty() ? EMPTY_GRAPH_LEVEL
                                     : *levels(graph).rbegin();
    }

    // A valid name is a non-empty string of English letters, digits and '_'.
    bool is_graph_name_valid(char const *name) {
        static regex const REGEX_GRAPH_NAME("[A-Za-z0-9_]+");
        return name && regex_match(name, REGEX_GRAPH_NAME);
    }

    // The find_* functions return nullptr if the object does not exist or if
    // any argument is nullptr.
    Collection *find_collection(CollectionId id) {
        auto it = collections().find(id);
        return it != collections().end() ? &it->second : nullptr;
    }

    Graph *find_graph(Collection *collection, char const *name) {
        if (!collection || !name) {
            return nullptr;
        }
        auto it = collection->find(name);
        return it != collection->end() ? &it->second : nullptr;
    }

    Graph *find_graph(CollectionId id, char const *name) {
        Collection *collection = find_collection(id);
        return find_graph(collection, name);
    }

    Neighbours *find_node(Graph *graph, Node node) {
        if (!graph) {
            return nullptr;
        }
        auto it = nodes(graph).find(node);
        return it != nodes(graph).end() ? &it->second : nullptr;
    }

    Neighbours *find_node(CollectionId id, char const *name, Node node) {
        Graph *graph = find_graph(id, name);
        return find_node(graph, node);
    }

    // Adds an isolated node with the smallest number not used in the graph
    // and returns that number. Requires graph to be non-null and to have
    // fewer than INT_MAX nodes.
    Node add_node(Graph *graph) {
        Node new_node;
        if (!available_nodes(graph).empty()) {
            auto smallest = available_nodes(graph).begin();
            new_node = *smallest;
            available_nodes(graph).erase(smallest);
        }
        else if (!nodes(graph).empty()) {
            new_node = nodes(graph).rbegin()->first + 1;
        }
        else {
            new_node = FIRST_NODE;
        }
        nodes(graph).try_emplace(new_node);
        return new_node;
    }

    // Adds the edge {x, y} with the given level. Returns false if the graph
    // or either node does not exist, if x == y or if the edge already exists.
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

    // Removes the edge {x, y} together with its level. Returns false if the
    // graph, either node or the edge does not exist.
    bool remove_edge(Graph *graph, Node x, Node y) {
        Neighbours *neighbours_x = find_node(graph, x);
        Neighbours *neighbours_y = find_node(graph, y);
        if (!neighbours_x || !neighbours_y) {
            return false;
        }

        auto edge_at_x = neighbours_x->find(y);
        if (edge_at_x == neighbours_x->end()) {
            return false;
        }

        // Erasing by iterator removes only one of possibly many equal levels.
        levels(graph).erase(levels(graph).find(edge_at_x->second));
        neighbours_x->erase(edge_at_x);
        neighbours_y->erase(x);
        return true;
    }
} // namespace

namespace cxx {
    long rgc_new_collection() {
        // Last issued identifier. Identifiers are never reused, even after
        // the collection is deleted.
        static CollectionId last_collection_id = -1;
        if (last_collection_id == LONG_MAX) {
            return -1;
        }
        ++last_collection_id;
        collections().try_emplace(last_collection_id);
        return last_collection_id;
    }

    void rgc_delete_collection(long id) {
        collections().erase(id);
    }

    bool rgc_new_graph(long id, char const *name, int n) {
        Collection *collection = find_collection(id);
        if (!collection || !is_graph_name_valid(name) || n < 0) {
            return false;
        }

        auto [it, inserted] = collection->try_emplace(name);
        if (!inserted) {
            return false;
        }

        // Nodes are added in increasing order, so end() is the right hint
        // and every insertion takes constant time.
        Graph *graph = &it->second;
        for (Node node = FIRST_NODE; node < n; ++node) {
            nodes(graph).try_emplace(nodes(graph).end(), node);
        }

        return true;
    }

    void rgc_delete_graph(long id, char const *name) {
        Collection *collection = find_collection(id);
        if (collection && name) {
            collection->erase(name);
        }
    }

    int rgc_graph_new_node(long id, char const *name) {
        Graph *graph = find_graph(id, name);
        // A new node gets the smallest unused number, which is at most the
        // number of nodes, so this limit keeps node numbers within int.
        if (!graph || nodes(graph).size() == INT_MAX) {
            return -1;
        }
        return add_node(graph);
    }

    bool rgc_graph_delete_node(long id, char const *name, int x) {
        Graph *graph = find_graph(id, name);
        if (!graph) {
            return false;
        }

        auto node = nodes(graph).find(x);
        if (node == nodes(graph).end()) {
            return false;
        }

        for (auto const &[neighbour, level] : node->second) {
            nodes(graph).at(neighbour).erase(x);
            levels(graph).erase(levels(graph).find(level));
        }
        nodes(graph).erase(node);

        // Keep available_nodes equal to the unused numbers below the largest
        // node number.
        AvailableNodes &available = available_nodes(graph);
        if (nodes(graph).empty()) {
            available.clear();
        }
        else if (nodes(graph).rbegin()->first < x) {
            Node new_max_node = nodes(graph).rbegin()->first;
            available.erase(available.upper_bound(new_max_node),
                            available.end());
        }
        else {
            available.insert(x);
        }

        return true;
    }

    bool rgc_graph_add_edge(long id, char const *name, int x, int y) {
        return add_edge(find_graph(id, name), x, y, ADDED_EDGE_LEVEL);
    }

    bool rgc_graph_delete_edge(long id, char const *name, int x, int y) {
        return remove_edge(find_graph(id, name), x, y);
    }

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

        auto it = collection->find(name);
        if (it == collection->end()) {
            return nullptr;
        }

        ++it;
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

    bool rgc_replace_edge(long id, char const *result_name,
                          char const *recipient_name, int w_1, int w_2,
                          char const *donor_name, int v_1, int v_2) {
        Collection *collection = find_collection(id);
        if (!collection) {
            return false;
        }

        if (!is_graph_name_valid(result_name)) {
            return false;
        }
        // The result will be inserted at this position. Using it later as
        // a hint avoids searching for result_name a second time.
        auto result_position = collection->lower_bound(result_name);
        if (result_position != collection->end() &&
            result_position->first == result_name) {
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

        // Every edge of the donor gets this level. If the donor has no edges,
        // no edge is added, so the limit does not apply.
        Level new_level = max(graph_level(donor), edge->second) + 1;
        if (!levels(donor).empty() && new_level > MAX_EDGE_LEVEL) {
            return false;
        }

        // v_1 and v_2 are identified with w_1 and w_2, so they do not add new
        // nodes. The donor has at least two nodes here.
        if (nodes(recipient).size() + nodes(donor).size() - 2 >
            static_cast<size_t>(INT_MAX)) {
            return false;
        }

        // The result starts as a copy of the recipient without the replaced
        // edge.
        auto it = collection->emplace_hint(result_position, result_name,
                                           *recipient);
        Graph *result = &it->second;
        remove_edge(result, w_1, w_2);

        // v_1 and v_2 become w_1 and w_2, every other donor node gets a new
        // number in the result.
        NodeMapping donor_to_result;
        donor_to_result.try_emplace(v_1, w_1);
        donor_to_result.try_emplace(v_2, w_2);
        for (auto const &[donor_node, donor_neighbours] : nodes(donor)) {
            if (donor_node == v_1 || donor_node == v_2) {
                continue;
            }
            donor_to_result.try_emplace(donor_node, add_node(result));
        }

        // Every edge is stored at both of its ends, so it is copied only from
        // the smaller one. It gets new_level instead of its level in the donor.
        for (auto const &[donor_node, donor_neighbours] : nodes(donor)) {
            for (auto const &[neighbour, level] : donor_neighbours) {
                if (donor_node > neighbour) {
                    continue;
                }
                add_edge(result, donor_to_result.at(donor_node),
                         donor_to_result.at(neighbour), new_level);
            }
        }

        return true;
    }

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
} // namespace cxx
