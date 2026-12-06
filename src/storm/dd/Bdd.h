#pragma once

#include <functional>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include "storm/dd/Handle.h"
#include "storm/dd/impl/BddImpl.h"
#include "storm/storage/BitVector.h"

namespace storm {
namespace logic {
enum class ComparisonType;
}

namespace dd {
class Odd;

/*!
 * A BDD of a backend that is chosen at runtime. Handles of different backends must not be mixed.
 * Every method forwards to the implementation (BddImpl) of the backend the handle holds.
 */
class Bdd {
   public:
    /*!
     * Creates a DD that encapsulates the given internal BDD of the manager's backend. For code that is specific to one backend.
     *
     * @param ddManager The manager responsible for this DD.
     * @param internalBdd The internal BDD to store.
     * @param containedMetaVariables The meta variables that appear in the DD.
     */
    template<DdType T>
    Bdd(DdManager const& ddManager, InternalBdd<T> const& internalBdd, std::set<storm::expressions::Variable> const& containedMetaVariables);

    // Instantiate all copy/move constructors/assignments with the default implementation.
    Bdd() = default;
    Bdd(Bdd const& other) = default;
    Bdd& operator=(Bdd const& other) = default;
    Bdd(Bdd&& other) = default;
    Bdd& operator=(Bdd&& other) = default;

    /*!
     * Creates a handle for the given implementation BDD.
     *
     * @param impl The implementation BDD of one of the backends.
     * @param manager The manager responsible for this DD.
     */
    template<DdType T>
    Bdd(storm::dd::BddImpl<T> impl, DdManager const* manager) : manager_(manager), impl_(std::move(impl)) {
        // Intentionally left empty.
    }

    /*!
     * Retrieves the backend of this DD.
     *
     * @return The DD library of the backend.
     */
    DdType getDdType() const;

    /*!
     * Retrieves the implementation BDD of the given backend.
     * Throws if the handle belongs to another backend.
     *
     * @return The implementation BDD.
     */
    template<DdType T>
    storm::dd::BddImpl<T> const& get() const {
        auto const* result = std::get_if<storm::dd::BddImpl<T>>(&impl_);
        STORM_LOG_THROW(result != nullptr, storm::exceptions::InvalidArgumentException, "The BDD belongs to a different DD library.");
        return *result;
    }

    /*!
     * Retrieves the manager that is responsible for this DD.
     *
     * A pointer to the manager that is responsible for this DD.
     */
    DdManager& getDdManager() const;

    /*!
     * Retrieves whether the given meta variable is contained in the DD.
     *
     * @param metaVariable The meta variable for which to query membership.
     * @return True iff the meta variable is contained in the DD.
     */
    bool containsMetaVariable(storm::expressions::Variable const& metaVariable) const;

    /*!
     * Retrieves whether the given meta variables are all contained in the DD.
     *
     * @param metaVariables The meta variables for which to query membership.
     * @return True iff all meta variables are contained in the DD.
     */
    bool containsMetaVariables(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Retrieves the set of all meta variables contained in the DD.
     *
     * @return The set of all meta variables contained in the DD.
     */
    std::set<storm::expressions::Variable> const& getContainedMetaVariables() const;

    /*!
     * Retrieves the set of all meta variables contained in the DD.
     *
     * @return The set of all meta variables contained in the DD.
     */
    std::set<storm::expressions::Variable>& getContainedMetaVariables();

    /*!
     * Adds the given set of meta variables to the DD.
     *
     * @param metaVariables The set of meta variables to add.
     */
    void addMetaVariables(std::set<storm::expressions::Variable> const& metaVariables);

    /*!
     * Adds the given meta variable to the set of meta variables that are contained in this DD.
     *
     * @param metaVariable The name of the meta variable to add.
     */
    void addMetaVariable(storm::expressions::Variable const& metaVariable);

    /*!
     * Removes the given meta variable to the set of meta variables that are contained in this DD.
     *
     * @param metaVariable The name of the meta variable to remove.
     */
    void removeMetaVariable(storm::expressions::Variable const& metaVariable);

    /*!
     * Removes the given set of meta variables from the DD.
     *
     * @param metaVariables The set of meta variables to remove.
     */
    void removeMetaVariables(std::set<storm::expressions::Variable> const& metaVariables);

    /*!
     * Constructs the BDD representation of the encoding with the given offset.
     *
     * @param ddManager The DD manager responsible for the resulting BDD.
     * @param targetOffset The offset to encode (interpreted within the ODD).
     * @param odd The ODD used for the translation from the explicit representation to a symbolic one.
     * @param metaVariables The meta variables to use for the symbolic encoding.
     */
    static Bdd getEncoding(DdManager const& ddManager, uint64_t targetOffset, storm::dd::Odd const& odd,
                           std::set<storm::expressions::Variable> const& metaVariables);

    /*!
     * Constructs a BDD representation of all encodings whose value is true in the given list of truth values.
     *
     * @param ddManager The DD manager responsible for the resulting BDD.
     * @param truthValues The truth values.
     * @param odd The ODD used for the translation from the explicit representation to a symbolic one.
     * @param metaVariables The meta variables to use for the symbolic encoding.
     */
    static Bdd fromVector(DdManager const& ddManager, storm::storage::BitVector const& truthValues, storm::dd::Odd const& odd,
                          std::set<storm::expressions::Variable> const& metaVariables);

    /*!
     * Constructs a BDD representation of all encodings that are in the requested relation with the given value.
     *
     * @param ddManager The DD manager responsible for the resulting BDD.
     * @param explicitValues The explicit values to compare to the given value.
     * @param odd The ODD used for the translation from the explicit representation to a symbolic one.
     * @param metaVariables The meta variables to use for the symbolic encoding.
     * @param comparisonType The relation that needs to hold for the values (wrt. to the given value).
     * @param value The value to compare with.
     */
    template<typename ValueType>
    static Bdd fromVector(DdManager const& ddManager, std::vector<ValueType> const& explicitValues, storm::dd::Odd const& odd,
                          std::set<storm::expressions::Variable> const& metaVariables, storm::logic::ComparisonType comparisonType, ValueType value);

    /*!
     * Retrieves whether the two BDDs represent the same function.
     *
     * @param other The BDD that is to be compared with the current one.
     * @return True if the BDDs represent the same function.
     */
    bool operator==(Bdd const& other) const;

    /*!
     * Retrieves whether the two BDDs represent different functions.
     *
     * @param other The BDD that is to be compared with the current one.
     * @return True if the BDDs represent the different functions.
     */
    bool operator!=(Bdd const& other) const;

    /*!
     * Performs an if-then-else with the given operands, i.e. maps all valuations that are mapped to a non-zero
     * function value to the function values specified by the first DD and all others to the function values
     * specified by the second DD.
     *
     * @param thenBdd The BDD defining the 'then' part.
     * @param elseBdd The BDD defining the 'else' part.
     * @return The resulting BDD.
     */
    Bdd ite(Bdd const& thenBdd, Bdd const& elseBdd) const;

    /*!
     * Performs an if-then-else with the given operands, i.e. maps all valuations that are mapped to true to the
     * function values specified by the first DD and all others to the function values specified by the second DD.
     *
     * @param thenAdd The ADD defining the 'then' part.
     * @param elseAdd The ADD defining the 'else' part.
     * @return The resulting ADD.
     */
    template<typename ValueType>
    Add<ValueType> ite(Add<ValueType> const& thenAdd, Add<ValueType> const& elseAdd) const;

    /*!
     * Performs a logical or of the current and the given BDD.
     *
     * @param other The second BDD used for the operation.
     * @return The logical or of the operands.
     */
    Bdd operator||(Bdd const& other) const;

    /*!
     * Performs a logical or of the current and the given BDD and assigns it to the current BDD.
     *
     * @param other The second BDD used for the operation.
     * @return A reference to the current BDD after the operation
     */
    Bdd& operator|=(Bdd const& other);

    /*!
     * Performs a logical and of the current and the given BDD.
     *
     * @param other The second BDD used for the operation.
     * @return The logical and of the operands.
     */
    Bdd operator&&(Bdd const& other) const;

    /*!
     * Performs a logical and of the current and the given BDD and assigns it to the current BDD.
     *
     * @param other The second BDD used for the operation.
     * @return A reference to the current BDD after the operation
     */
    Bdd& operator&=(Bdd const& other);

    /*!
     * Performs a logical iff of the current and the given BDD.
     *
     * @param other The second BDD used for the operation.
     * @return The logical iff of the operands.
     */
    Bdd iff(Bdd const& other) const;

    /*!
     * Performs a logical exclusive-or of the current and the given BDD.
     *
     * @param other The second BDD used for the operation.
     * @return The logical exclusive-or of the operands.
     */
    Bdd exclusiveOr(Bdd const& other) const;

    /*!
     * Performs a logical implication of the current and the given BDD.
     *
     * @param other The second BDD used for the operation.
     * @return The logical implication of the operands.
     */
    Bdd implies(Bdd const& other) const;

    /*!
     * Logically inverts the current BDD.
     *
     * @return The resulting BDD.
     */
    Bdd operator!() const;

    /*!
     * Logically complements the current BDD.
     *
     * @return A reference to the current BDD after the operation.
     */
    Bdd& complement();

    /*!
     * Existentially abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Bdd existsAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Similar to <code>existsAbstract</code>, but does not abstract from the variables but rather picks a
     * valuation of each of the meta variables "to abstract from" such that for this valuation, there exists a
     * valuation (of the other variables) that that make the function evaluate to true.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Bdd existsAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Universally abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Bdd universalAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Computes the logical and of the current and the given BDD and existentially abstracts from the given set
     * of variables.
     *
     * @param other The second BDD for the logical and.
     * @param existentialVariables The variables from which to existentially abstract.
     * @return A BDD representing the result.
     */
    Bdd andExists(Bdd const& other, std::set<storm::expressions::Variable> const& existentialVariables) const;

    /*!
     * Computes the constraint of the current BDD with the given constraint. That is, the function value of the
     * resulting BDD will be the same as the current ones for all assignments mapping to one in the constraint
     * and may be different otherwise.
     *
     * @param constraint The constraint to use for the operation.
     * @return The resulting BDD.
     */
    Bdd constrain(Bdd const& constraint) const;

    /*!
     * Computes the restriction of the current BDD with the given constraint. That is, the function value of the
     * resulting DD will be the same as the current ones for all assignments mapping to one in the constraint
     * and may be different otherwise.
     *
     * @param constraint The constraint to use for the operation.
     * @return The resulting BDD.
     */
    Bdd restrict(Bdd const& constraint) const;

    /*!
     * Computes the relational product of the current BDD and the given BDD representing a relation.
     * Note that this operation assumes that the row and column variables are interleaved and that the relation
     * only contains the row and column variables.
     *
     * @param relation The relation to use.
     * @param rowMetaVariables The row meta variables used in the relation.
     * @param columnMetaVariables The row meta variables used in the relation.
     * @return The relational product.
     */
    Bdd relationalProduct(Bdd const& relation, std::set<storm::expressions::Variable> const& rowMetaVariables,
                          std::set<storm::expressions::Variable> const& columnMetaVariables) const;

    /*!
     * Computes the inverse relational product of the current BDD and the given BDD representing a relation.
     * Note that this operation assumes that the row and column variables are interleaved and that the relation
     * only contains the row and column variables.
     *
     * @param relation The relation to use.
     * @param rowMetaVariables The row meta variables used in the relation.
     * @param columnMetaVariables The row meta variables used in the relation.
     * @return The inverse relational product.
     */
    Bdd inverseRelationalProduct(Bdd const& relation, std::set<storm::expressions::Variable> const& rowMetaVariables,
                                 std::set<storm::expressions::Variable> const& columnMetaVariables) const;

    /*!
     * Computes the inverse relational product of the current BDD and the given BDD representing a relation that
     * contains more variables than just the row and column variables.
     * Note that this operation assumes that the row and column variables are interleaved.
     *
     * @param relation The relation to use.
     * @param rowMetaVariables The row meta variables used in the relation.
     * @param columnMetaVariables The row meta variables used in the relation.
     * @return The inverse relational product.
     */
    Bdd inverseRelationalProductWithExtendedRelation(Bdd const& relation, std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                     std::set<storm::expressions::Variable> const& columnMetaVariables) const;

    /*!
     * Swaps the given pairs of meta variables in the BDD. The pairs of meta variables must be guaranteed to have
     * the same number of underlying BDD variables.
     *
     * @param metaVariablePairs A vector of meta variable pairs that are to be swapped for one another.
     * @return The resulting BDD.
     */
    Bdd swapVariables(std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const;

    /*!
     * Renames the given meta variables in the BDD. The number of the underlying DD variables of the both meta
     * variable sets needs to agree.
     *
     * @param from The meta variables to be renamed. The current BDD needs to contain all these meta variables.
     * @param to The meta variables that are the target of the renaming process. The current BDD must not contain
     * any of these meta variables.
     * @return The resulting BDD.
     */
    Bdd renameVariables(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const;

    /*!
     * Renames the given meta variables in the BDD. The number of the underlying DD variables of the meta
     * variable set needs to be at least as large as the meta variable set. If the amount of variables coincides,
     * this operation coincides with renameVariables. Otherwise, it first abstracts from the superfluous variables
     * and then performs the renaming.
     *
     * @param from The meta variables to be renamed. The current ADD needs to contain all these meta variables.
     * @param to The meta variables that are the target of the renaming process. The current ADD must not contain
     * any of these meta variables.
     * @return The resulting ADD.
     */
    Bdd renameVariablesAbstract(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const;

    /*!
     * Renames the given meta variables in the BDD. The number of the underlying DD variables of the meta
     * variable set needs to be at most as large as the meta variable set. If the amount of variables coincides,
     * this operation coincides with renameVariables. Otherwise, it first adds a unique encoding in terms of the
     * superfluous variables and then performs the renaming.
     *
     * @param from The meta variables to be renamed. The current ADD needs to contain all these meta variables.
     * @param to The meta variables that are the target of the renaming process. The current ADD must not contain
     * any of these meta variables.
     * @return The resulting ADD.
     */
    Bdd renameVariablesConcretize(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const;

    /*!
     * Retrieves whether this DD represents the constant one function.
     *
     * @return True if this DD represents the constant one function.
     */
    bool isOne() const;

    /*!
     * Retrieves whether this DD represents the constant zero function.
     *
     * @return True if this DD represents the constant zero function.
     */
    bool isZero() const;

    /*!
     * Converts a BDD to an equivalent ADD.
     *
     * @return The corresponding ADD.
     */
    template<typename ValueType>
    Add<ValueType> toAdd() const;

    /*!
     * Splits the BDD along the given variables (must be at the top).
     */
    std::vector<Bdd> split(std::set<storm::expressions::Variable> const& variables) const;

    /*!
     * Converts the BDD to a bit vector. The given offset-labeled DD is used to determine the correct row of
     * each entry.
     *
     * @param rowOdd The ODD used for determining the correct row.
     * @return The bit vector that is represented by this BDD.
     */
    storm::storage::BitVector toVector(storm::dd::Odd const& rowOdd) const;

    /*!
     * Translates the function the BDD is representing to a set of expressions that characterize the function.
     *
     * @param manager The manager that is used to build the expression and, in particular, create new variables in.
     * @return A list of expressions representing the function of the BDD and a mapping of DD variable indices to
     * the variables that represent these variables in the expressions.
     */
    std::pair<std::vector<storm::expressions::Expression>, std::unordered_map<uint_fast64_t, storm::expressions::Variable>> toExpression(
        storm::expressions::ExpressionManager& manager) const;

    Bdd getSupport() const;

    uint_fast64_t getNonZeroCount() const;

    uint_fast64_t getLeafCount() const;

    uint_fast64_t getNodeCount() const;

    uint_fast64_t getIndex() const;

    uint_fast64_t getLevel() const;

    void exportToDot(std::string const& filename, bool showVariablesIfPossible = true) const;

    void exportToText(std::string const& filename) const;

    /*!
     * Retrieves the cube of all given meta variables.
     *
     * @param manager Dd manager.
     * @param metaVariables The variables for which to create the cube.
     * @return The resulting cube.
     */
    static Bdd getCube(DdManager const& manager, std::set<storm::expressions::Variable> const& metaVariables);

    /*!
     * Creates an ODD based on the current BDD.
     *
     * @return The corresponding ODD.
     */
    Odd createOdd() const;

    /*!
     * Filters the given explicit vector using the symbolic representation of which values to select.
     *
     * @param odd The ODD used for the translation from symbolic to explicit.
     * @param values The value vector from which to select the values.
     * @return The resulting vector.
     */
    template<typename ValueType>
    std::vector<ValueType> filterExplicitVector(Odd const& odd, std::vector<ValueType> const& values) const;

    /*!
     * Filters the given explicit vector using the symbolic representation of which values to select.
     *
     * @param odd The ODD used for the translation from symbolic to explicit.
     * @param values The value vector from which to select the values.
     * @return The resulting vector.
     */
    storm::storage::BitVector filterExplicitVector(Odd const& odd, storm::storage::BitVector const& values) const;

    /*!
     * Retrieves the internal BDD of the given backend. For code that is specific to one backend.
     * Throws if the handle belongs to another backend.
     */
    template<DdType T>
    InternalBdd<T> const& getInternalBdd() const {
        return get<T>().getInternalBdd();
    }

   private:
    friend struct detail::Access;

    // The manager responsible for this DD.
    DdManager const* manager_ = nullptr;

    // The implementation BDD that depends on the chosen library.
    detail::BddVariant impl_;
};

namespace detail {
template<DdType T>
storm::dd::BddImpl<T> const& unwrap(Bdd const& bdd) {
    return bdd.template get<T>();
}

template<DdType T>
std::vector<storm::dd::BddImpl<T>> unwrap(std::vector<Bdd> const& bdds) {
    std::vector<storm::dd::BddImpl<T>> result;
    result.reserve(bdds.size());
    for (auto const& bdd : bdds) {
        result.push_back(bdd.template get<T>());
    }
    return result;
}

template<DdType T>
struct Lift<storm::dd::BddImpl<T>> {
    static Bdd apply(storm::dd::BddImpl<T>&& bdd, DdManager const* manager) {
        return Bdd(std::move(bdd), manager);
    }
    static Bdd apply(storm::dd::BddImpl<T> const& bdd, DdManager const* manager) {
        return Bdd(bdd, manager);
    }
};
}  // namespace detail
}  // namespace dd
}  // namespace storm

namespace std {
template<>
struct hash<storm::dd::Bdd> {
    std::size_t operator()(storm::dd::Bdd const& key) const {
        return std::visit([](auto const& impl) { return std::hash<std::remove_cvref_t<decltype(impl)>>()(impl); }, storm::dd::detail::Access::impl(key));
    }
};
}  // namespace std
