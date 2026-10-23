#include <assert.h>
#include "recursive_graph_collections.h"

#ifndef LEVEL_MAX
#define LEVEL_MAX 4
#endif

int main(void) {
    assert(rgc_max_level() == LEVEL_MAX - 1);
    return 0;
}
