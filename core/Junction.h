#pragma once
#include <string>

// The AVL is keyed by id. The name and type are the stored record details.
struct Junction {
    int id = 0;
    std::string name;
    std::string type;
};
