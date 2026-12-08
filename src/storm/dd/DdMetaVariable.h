#pragma once

#include <string>
#include <vector>

#include "storm/dd/Bdd.h"
#include "storm/dd/Handle.h"
#include "storm/dd/impl/DdMetaVariableImpl.h"

namespace storm {
namespace dd {

/*!
 * A meta variable of a backend that is chosen at runtime.
 * Every method forwards to the implementation (DdMetaVariableImpl) of the backend.
 */
class DdMetaVariable {
   public:
    /*!
     * Creates a handle for the given implementation meta variable.
     *
     * @param impl The implementation meta variable of one of the backends.
     * @param manager The manager responsible for the meta variable.
     */
    template<DdType T>
    DdMetaVariable(storm::dd::DdMetaVariableImpl<T> const& impl, DdManager const* manager) : impl_(impl), cube_(impl.getCube(), manager) {
        // Intentionally left empty.
    }

    /*!
     * Retrieves the name of the meta variable.
     *
     * @return The name of the variable.
     */
    std::string const& getName() const;

    /*!
     * Retrieves the type of the meta variable.
     *
     * @return The type of the meta variable.
     */
    MetaVariableType getType() const;

    /*!
     * Retrieves the lowest value of the range of the variable.
     *
     * @return The lowest value of the range of the variable.
     */
    int_fast64_t getLow() const;

    /*!
     * Retrieves whether the variable has an upper bound.
     *
     * @return True iff the variable has an upper bound.
     */
    bool hasHigh() const;

    /*!
     * Retrieves the highest value of the range of the variable.
     *
     * @return The highest value of the range of the variable.
     */
    int_fast64_t getHigh() const;

    /*!
     * Retrieves whether the meta variable can represent the given value.
     *
     * @param value The value to check for legality.
     * @return True iff the value is legal.
     */
    bool canRepresent(int_fast64_t value) const;

    /*!
     * Retrieves the number of DD variables for this meta variable.
     *
     * @return The number of DD variables for this meta variable.
     */
    std::size_t getNumberOfDdVariables() const;

    /*!
     * Retrieves the cube of all variables that encode this meta variable.
     *
     * @return The cube of all variables that encode this meta variable.
     */
    Bdd const& getCube() const;

    /*!
     * Retrieves the highest index of all DD variables belonging to this meta variable.
     */
    uint64_t getLowestIndex() const;

    /*!
     * Retrieves the highest level of all DD variables belonging to this meta variable.
     */
    uint64_t getHighestLevel() const;

    /*!
     * Retrieves the indices of the DD variables associated with this meta variable.
     *
     * @param sortedByLevel If true, the indices are sorted by their level.
     */
    std::vector<uint64_t> getIndices(bool sortedByLevel = true) const;

    /*!
     * Retrieves the indices and levels of the DD variables associated with this meta variable.
     */
    std::vector<std::pair<uint64_t, uint64_t>> getIndicesAndLevels() const;

   private:
    // The implementation meta variable that depends on the chosen library.
    detail::MetaVariableVariant impl_;

    // The cube consisting of all variables that encode the meta variable (as a handle, created once).
    Bdd cube_;
};
}  // namespace dd
}  // namespace storm
