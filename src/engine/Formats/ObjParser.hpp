#pragma once

#include "../Mesh.hpp"

#include <string>

namespace tridi {

class ObjParser {
public:
    ObjParser() = default;
    ~ObjParser() = default;

    Mesh parse(const std::string& filename);

private:

};

} // namespace tridi