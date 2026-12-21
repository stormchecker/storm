#pragma once

#include <ostream>

namespace storm {
namespace models {

/*!
 * The representation of a model: either sparse or symbolic (decision diagrams). The DD library of a symbolic model is chosen at runtime.
 */
enum class ModelRepresentation { Sparse, Symbolic };
std::ostream& operator<<(std::ostream& os, ModelRepresentation const& representation);

}  // namespace models
}  // namespace storm
