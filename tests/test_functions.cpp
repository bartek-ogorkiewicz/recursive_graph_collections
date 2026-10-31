#include <cassert>
#include <climits>
#include <string>

#include "recursive_graph_collections.h"

using namespace cxx;

namespace {

void test_collections() {
    long a = rgc_new_collection();
    long b = rgc_new_collection();
    assert(a >= 0);
    assert(b == a + 1);
    assert(rgc_size(a) == 0);

    rgc_delete_collection(a);
    assert(rgc_size(a) == -1);
    rgc_delete_collection(a);
    rgc_delete_collection(-1);

    long c = rgc_new_collection();
    assert(c == b + 1);
    assert(rgc_size(b) == 0);

    rgc_delete_collection(b);
    rgc_delete_collection(c);
}

void test_new_graph() {
    long c = rgc_new_collection();

    assert(rgc_new_graph(c, "G", 3));
    assert(rgc_count_nodes(c, "G") == 3);
    assert(rgc_count_edges(c, "G") == 0);
    assert(!rgc_new_graph(c, "G", 5));
    assert(rgc_count_nodes(c, "G") == 3);

    assert(rgc_new_graph(c, "a_Z_09", 0));
    assert(rgc_new_graph(c, "_", 1));
    assert(rgc_size(c) == 3);

    assert(!rgc_new_graph(c, "", 1));
    assert(!rgc_new_graph(c, "a b", 1));
    assert(!rgc_new_graph(c, "a-b", 1));
    assert(!rgc_new_graph(c, nullptr, 1));
    assert(!rgc_new_graph(c, "H", -1));
    assert(!rgc_new_graph(c + 1, "H", 1));
    assert(rgc_size(c) == 3);

    char name[] = "copy";
    assert(rgc_new_graph(c, name, 1));
    name[0] = 'X';
    assert(rgc_count_nodes(c, "copy") == 1);
    assert(rgc_count_nodes(c, "Xopy") == -1);

    rgc_delete_collection(c);
}

void test_delete_graph() {
    long c = rgc_new_collection();
    assert(rgc_new_graph(c, "A", 2));
    assert(rgc_new_graph(c, "B", 2));

    rgc_delete_graph(c, "A");
    assert(rgc_size(c) == 1);
    assert(rgc_count_nodes(c, "A") == -1);

    rgc_delete_graph(c, "A");
    rgc_delete_graph(c, nullptr);
    rgc_delete_graph(c + 1, "B");
    assert(rgc_size(c) == 1);

    assert(rgc_new_graph(c, "A", 1));
    assert(rgc_count_nodes(c, "A") == 1);

    rgc_delete_collection(c);
}

void test_new_node() {
    long c = rgc_new_collection();
    assert(rgc_new_graph(c, "G", 0));

    assert(rgc_graph_new_node(c, "G") == 0);
    assert(rgc_graph_new_node(c, "G") == 1);
    assert(rgc_graph_new_node(c, "G") == 2);
    assert(rgc_graph_new_node(c, "G") == 3);

    assert(rgc_graph_delete_node(c, "G", 1));
    assert(rgc_graph_delete_node(c, "G", 2));
    assert(rgc_graph_new_node(c, "G") == 1);
    assert(rgc_graph_new_node(c, "G") == 2);
    assert(rgc_graph_new_node(c, "G") == 4);

    assert(rgc_graph_delete_node(c, "G", 4));
    assert(rgc_graph_delete_node(c, "G", 3));
    assert(rgc_graph_new_node(c, "G") == 3);

    assert(rgc_graph_new_node(c, "nope") == -1);
    assert(rgc_graph_new_node(c, nullptr) == -1);
    assert(rgc_graph_new_node(c + 1, "G") == -1);

    rgc_delete_collection(c);
}

void test_delete_node() {
    long c = rgc_new_collection();
    assert(rgc_new_graph(c, "G", 4));
    assert(rgc_graph_add_edge(c, "G", 0, 1));
    assert(rgc_graph_add_edge(c, "G", 0, 2));
    assert(rgc_graph_add_edge(c, "G", 2, 3));

    assert(rgc_graph_delete_node(c, "G", 0));
    assert(rgc_count_nodes(c, "G") == 3);
    assert(rgc_count_edges(c, "G") == 1);
    assert(rgc_first_edge(c, "G", 1) == -1);
    assert(rgc_first_edge(c, "G", 2) == 3);

    assert(!rgc_graph_delete_node(c, "G", 0));
    assert(!rgc_graph_delete_node(c, "G", -1));
    assert(!rgc_graph_delete_node(c, "G", 100));
    assert(!rgc_graph_delete_node(c, nullptr, 1));
    assert(!rgc_graph_delete_node(c, "nope", 1));

    assert(rgc_graph_delete_node(c, "G", 1));
    assert(rgc_graph_delete_node(c, "G", 2));
    assert(rgc_graph_delete_node(c, "G", 3));
    assert(rgc_count_nodes(c, "G") == 0);
    assert(rgc_count_edges(c, "G") == 0);
    assert(rgc_size(c) == 1);
    assert(rgc_graph_new_node(c, "G") == 0);

    rgc_delete_collection(c);
}

void test_add_delete_edge() {
    long c = rgc_new_collection();
    assert(rgc_new_graph(c, "G", 3));

    assert(rgc_graph_add_edge(c, "G", 0, 1));
    assert(!rgc_graph_add_edge(c, "G", 0, 1));
    assert(!rgc_graph_add_edge(c, "G", 1, 0));
    assert(!rgc_graph_add_edge(c, "G", 2, 2));
    assert(!rgc_graph_add_edge(c, "G", 0, 3));
    assert(!rgc_graph_add_edge(c, "G", -1, 0));
    assert(!rgc_graph_add_edge(c, nullptr, 0, 2));
    assert(!rgc_graph_add_edge(c + 1, "G", 0, 2));
    assert(rgc_count_edges(c, "G") == 1);
    assert(rgc_edge_level(c, "G", 0, 1) == 0);

    assert(!rgc_graph_delete_edge(c, "G", 1, 2));
    assert(!rgc_graph_delete_edge(c, "G", 0, 5));
    assert(!rgc_graph_delete_edge(c, nullptr, 0, 1));
    assert(rgc_graph_delete_edge(c, "G", 1, 0));
    assert(!rgc_graph_delete_edge(c, "G", 0, 1));
    assert(rgc_count_edges(c, "G") == 0);
    assert(rgc_count_nodes(c, "G") == 3);

    rgc_delete_collection(c);
}

void test_graph_traversal() {
    long c = rgc_new_collection();
    assert(rgc_first_graph(c) == nullptr);

    assert(rgc_new_graph(c, "b", 0));
    assert(rgc_new_graph(c, "B", 0));
    assert(rgc_new_graph(c, "a", 0));
    assert(rgc_new_graph(c, "_", 0));
    assert(rgc_new_graph(c, "1", 0));

    char const *name = rgc_first_graph(c);
    for (std::string expected : {"1", "B", "_", "a", "b"}) {
        assert(name != nullptr);
        assert(name == expected);
        name = rgc_next_graph(c, name);
    }
    assert(name == nullptr);

    assert(std::string(rgc_next_graph(c, "A")) == "B");
    assert(std::string(rgc_next_graph(c, "0")) == "1");
    assert(rgc_next_graph(c, "z") == nullptr);
    assert(rgc_next_graph(c, nullptr) == nullptr);
    assert(rgc_next_graph(c + 1, "a") == nullptr);
    assert(rgc_first_graph(c + 1) == nullptr);

    rgc_delete_collection(c);
}

void test_node_traversal() {
    long c = rgc_new_collection();
    assert(rgc_new_graph(c, "G", 6));
    assert(rgc_graph_delete_node(c, "G", 0));
    assert(rgc_graph_delete_node(c, "G", 2));
    assert(rgc_graph_delete_node(c, "G", 3));

    assert(rgc_first_node(c, "G") == 1);
    assert(rgc_next_node(c, "G", 1) == 4);
    assert(rgc_next_node(c, "G", 2) == 4);
    assert(rgc_next_node(c, "G", 4) == 5);
    assert(rgc_next_node(c, "G", 5) == -1);
    assert(rgc_next_node(c, "G", -1) == 1);
    assert(rgc_next_node(c, "G", INT_MIN) == 1);

    assert(rgc_new_graph(c, "E", 0));
    assert(rgc_first_node(c, "E") == -1);
    assert(rgc_next_node(c, "E", 0) == -1);
    assert(rgc_first_node(c, nullptr) == -1);
    assert(rgc_next_node(c, "nope", 0) == -1);

    rgc_delete_collection(c);
}

void test_edge_traversal() {
    long c = rgc_new_collection();
    assert(rgc_new_graph(c, "G", 5));
    assert(rgc_graph_add_edge(c, "G", 2, 4));
    assert(rgc_graph_add_edge(c, "G", 2, 0));
    assert(rgc_graph_add_edge(c, "G", 2, 3));

    assert(rgc_first_edge(c, "G", 2) == 0);
    assert(rgc_next_edge(c, "G", 2, 0) == 3);
    assert(rgc_next_edge(c, "G", 2, 3) == 4);
    assert(rgc_next_edge(c, "G", 2, 4) == -1);
    assert(rgc_next_edge(c, "G", 2, 1) == 3);
    assert(rgc_next_edge(c, "G", 2, -1) == 0);

    assert(rgc_first_edge(c, "G", 4) == 2);
    assert(rgc_first_edge(c, "G", 1) == -1);
    assert(rgc_first_edge(c, "G", 7) == -1);
    assert(rgc_next_edge(c, "G", 7, -1) == -1);
    assert(rgc_first_edge(c, nullptr, 2) == -1);
    assert(rgc_next_edge(c, "nope", 2, 0) == -1);

    rgc_delete_collection(c);
}

void test_replace_edge() {
    long c = rgc_new_collection();
    ssize_t max_level = rgc_max_level();

    assert(rgc_new_graph(c, "R", 3));
    assert(rgc_graph_add_edge(c, "R", 0, 1));
    assert(rgc_graph_add_edge(c, "R", 1, 2));
    assert(rgc_new_graph(c, "D", 3));
    assert(rgc_graph_add_edge(c, "D", 0, 1));
    assert(rgc_graph_add_edge(c, "D", 1, 2));
    assert(rgc_graph_add_edge(c, "D", 0, 2));

    if (max_level >= 1) {
        assert(rgc_replace_edge(c, "W", "R", 1, 2, "D", 0, 1));
        assert(rgc_count_nodes(c, "W") == 4);
        assert(rgc_count_edges(c, "W") == 4);
        assert(rgc_edge_level(c, "W", 0, 1) == 0);
        assert(rgc_edge_level(c, "W", 1, 2) == 1);
        assert(rgc_edge_level(c, "W", 2, 3) == 1);
        assert(rgc_edge_level(c, "W", 1, 3) == 1);
        assert(rgc_graph_level(c, "W") == 1);

        assert(rgc_count_nodes(c, "R") == 3);
        assert(rgc_count_edges(c, "R") == 2);
        assert(rgc_count_edges(c, "D") == 3);

        assert(rgc_replace_edge(c, "S", "D", 0, 1, "D", 2, 0));
        assert(rgc_count_nodes(c, "S") == 4);
        assert(rgc_count_edges(c, "S") == 5);
    }
    else {
        assert(!rgc_replace_edge(c, "W", "R", 1, 2, "D", 0, 1));
    }

    assert(rgc_new_graph(c, "E", 2));
    assert(rgc_replace_edge(c, "X", "R", 0, 1, "E", 0, 1));
    assert(rgc_count_nodes(c, "X") == 3);
    assert(rgc_count_edges(c, "X") == 1);
    assert(rgc_edge_level(c, "X", 0, 1) == -1);

    ssize_t size = rgc_size(c);
    assert(!rgc_replace_edge(c, "R", "R", 0, 1, "D", 0, 1));
    assert(!rgc_replace_edge(c, "", "R", 0, 1, "D", 0, 1));
    assert(!rgc_replace_edge(c, nullptr, "R", 0, 1, "D", 0, 1));
    assert(!rgc_replace_edge(c, "Y", "nope", 0, 1, "D", 0, 1));
    assert(!rgc_replace_edge(c, "Y", "R", 0, 1, nullptr, 0, 1));
    assert(!rgc_replace_edge(c, "Y", "R", 0, 2, "D", 0, 1));
    assert(!rgc_replace_edge(c, "Y", "R", 0, 1, "D", 1, 1));
    assert(!rgc_replace_edge(c, "Y", "R", 0, 1, "D", 0, 5));
    assert(!rgc_replace_edge(c + 1, "Y", "R", 0, 1, "D", 0, 1));
    assert(rgc_size(c) == size);
    assert(rgc_count_nodes(c, "Y") == -1);

    rgc_delete_collection(c);
}

void test_levels() {
    long c = rgc_new_collection();
    ssize_t max_level = rgc_max_level();
    assert(max_level >= 0);

    assert(rgc_new_graph(c, "L0", 2));
    assert(rgc_graph_add_edge(c, "L0", 0, 1));
    assert(rgc_graph_level(c, "L0") == 0);

    std::string previous = "L0";
    for (ssize_t level = 1; level <= max_level; ++level) {
        std::string current = "L" + std::to_string(level);
        assert(rgc_replace_edge(c, current.c_str(), previous.c_str(), 0, 1,
                                previous.c_str(), 0, 1));
        assert(rgc_graph_level(c, current.c_str()) == level);
        assert(rgc_edge_level(c, current.c_str(), 1, 0) == level);
        previous = current;
    }
    assert(!rgc_replace_edge(c, "Top", previous.c_str(), 0, 1,
                             previous.c_str(), 0, 1));

    assert(rgc_edge_level(c, "L0", 0, 5) == -1);
    assert(rgc_edge_level(c, nullptr, 0, 1) == -1);
    assert(rgc_graph_level(c, nullptr) == -1);
    assert(rgc_graph_level(c, "nope") == -1);

    rgc_delete_collection(c);
}

void test_counts() {
    long c = rgc_new_collection();
    assert(rgc_size(c) == 0);
    assert(rgc_new_graph(c, "G", 4));
    assert(rgc_graph_add_edge(c, "G", 0, 1));
    assert(rgc_graph_add_edge(c, "G", 2, 3));
    assert(rgc_size(c) == 1);
    assert(rgc_count_nodes(c, "G") == 4);
    assert(rgc_count_edges(c, "G") == 2);

    assert(rgc_count_nodes(c, "nope") == -1);
    assert(rgc_count_edges(c, nullptr) == -1);
    assert(rgc_size(c + 1) == -1);

    rgc_delete_collection(c);
    assert(rgc_size(c) == -1);
    assert(rgc_count_nodes(c, "G") == -1);
}

} // namespace

int main() {
    test_collections();
    test_new_graph();
    test_delete_graph();
    test_new_node();
    test_delete_node();
    test_add_delete_edge();
    test_graph_traversal();
    test_node_traversal();
    test_edge_traversal();
    test_replace_edge();
    test_levels();
    test_counts();
}
