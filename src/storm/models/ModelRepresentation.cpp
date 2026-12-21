#include "storm/models/ModelRepresentation.h"

namespace storm {
namespace models {

std::ostream& operator<<(std::ostream& os, ModelRepresentation const& representation) {
    os << (representation == ModelRepresentation::Sparse ? "sparse" : "symbolic");
    return os;
}
}  // namespace models
}  // namespace storm
