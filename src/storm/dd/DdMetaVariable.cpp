#include "storm/dd/DdMetaVariable.h"

#include "storm/dd/ImplForwarding.h"

namespace storm {
namespace dd {

std::string const& DdMetaVariable::getName() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getName));
}

MetaVariableType DdMetaVariable::getType() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getType));
}

int_fast64_t DdMetaVariable::getLow() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getLow));
}

bool DdMetaVariable::hasHigh() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(hasHigh));
}

int_fast64_t DdMetaVariable::getHigh() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getHigh));
}

bool DdMetaVariable::canRepresent(int_fast64_t value) const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(canRepresent), value);
}

std::size_t DdMetaVariable::getNumberOfDdVariables() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getNumberOfDdVariables));
}

Bdd const& DdMetaVariable::getCube() const {
    return cube_;
}

uint64_t DdMetaVariable::getLowestIndex() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getLowestIndex));
}

uint64_t DdMetaVariable::getHighestLevel() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getHighestLevel));
}

std::vector<uint64_t> DdMetaVariable::getIndices(bool sortedByLevel) const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getIndices), sortedByLevel);
}

std::vector<std::pair<uint64_t, uint64_t>> DdMetaVariable::getIndicesAndLevels() const {
    return detail::forward(nullptr, impl_, STORM_DD_CALL(getIndicesAndLevels));
}

}  // namespace dd
}  // namespace storm
