#pragma once

#include <boost/optional.hpp>
#include <functional>
#include <memory>
#include <set>
#include <unordered_map>

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdMetaVariable.h"
#include "storm/dd/Handle.h"
#include "storm/dd/impl/DdManagerImpl.h"
#include "storm/expressions/Variable.h"

namespace storm {
class Environment;
}  // namespace storm

namespace storm {
namespace dd {

/*!
 * A DD manager of a backend that is chosen at runtime.
 * Every method forwards to the implementation (DdManagerImpl) of the backend.
 */
class DdManager : public std::enable_shared_from_this<DdManager> {
   public:
    /*!
     * Creates an empty manager without any meta variables.
     *
     * @param type The DD library to use.
     * @param env The environment providing the settings for the DD library.
     */
    static std::shared_ptr<DdManager> create(DdType type, storm::Environment const& env);

    /*!
     * Creates a new manager that is configured according to a default environment.
     *
     * @param type The DD library to use.
     */
    static std::shared_ptr<DdManager> createWithDefaultEnvironment(DdType type);

    // Explicitly forbid copying a DdManager. It is only accessible via shared pointers.
    DdManager(DdManager const& other) = delete;
    DdManager& operator=(DdManager const& other) = delete;

    std::shared_ptr<DdManager> asSharedPointer();
    std::shared_ptr<DdManager const> asSharedPointer() const;

    /*!
     * Retrieves the backend of this manager.
     *
     * @return The DD library of the backend.
     */
    DdType getDdType() const;

    /*!
     * Retrieves the implementation manager of the given backend.
     * Throws if the manager belongs to another backend.
     *
     * @return The implementation manager.
     */
    template<DdType T>
    storm::dd::DdManagerImpl<T>& get() const {
        auto const* result = std::get_if<std::unique_ptr<storm::dd::DdManagerImpl<T>>>(&impl_);
        STORM_LOG_THROW(result != nullptr, storm::exceptions::InvalidArgumentException, "The DD manager belongs to a different DD library.");
        return **result;
    }

    /*!
     * Retrieves a BDD representing the constant one function.
     *
     * @return A BDD representing the constant one function.
     */
    Bdd getBddOne() const;

    /*!
     * Retrieves an ADD representing the constant one function.
     *
     * @return An ADD representing the constant one function.
     */
    template<typename ValueType>
    Add<ValueType> getAddOne() const;

    /*!
     * Retrieves a BDD representing the constant zero function.
     *
     * @return A BDD representing the constant zero function.
     */
    Bdd getBddZero() const;

    /*!
     * Retrieves an ADD representing the constant zero function.
     *
     * @return An ADD representing the constant zero function.
     */
    template<typename ValueType>
    Add<ValueType> getAddZero() const;

    /*!
     * Retrieves an ADD representing an undefined value.
     *
     * @return An ADD representing an undefined value.
     */
    template<typename ValueType>
    Add<ValueType> getAddUndefined() const;

    /*!
     * Retrieves an ADD representing the constant infinity function.
     *
     * @return An ADD representing the constant infinity function.
     */
    template<typename ValueType>
    Add<ValueType> getInfinity() const;

    /*!
     * Retrieves an ADD representing the constant function with the given value.
     *
     * @return An ADD representing the constant function with the given value.
     */
    template<typename ValueType>
    Add<ValueType> getConstant(ValueType const& value) const;

    /*!
     * Retrieves the BDD representing the function that maps all inputs which have the given meta variable equal
     * to the given value one.
     *
     * @param variable The expression variable associated with the meta variable.
     * @param value The value the meta variable is supposed to have.
     * @param mostSignificantBitAtTop A flag indicating whether the most significant bit of the value is to be
     * encoded with the topmost variable or the bottommost.
     * @return The DD representing the function that maps all inputs which have the given meta variable equal
     * to the given value one.
     */
    Bdd getEncoding(storm::expressions::Variable const& variable, int_fast64_t value, bool mostSignificantBitAtTop = true) const;

    /*!
     * Retrieves the BDD representing the range of the meta variable, i.e., a function that maps all legal values
     * of the range of the meta variable to one.
     *
     * @param variable The expression variable associated with the meta variable.
     * @return The range of the meta variable.
     */
    Bdd getRange(storm::expressions::Variable const& variable) const;

    /*!
     * Retrieves the ADD representing the identity of the meta variable, i.e., a function that maps all legal
     * values of the range of the meta variable to the values themselves.
     *
     * @param variable The expression variable associated with the meta variable.
     * @return The identity of the meta variable.
     */
    template<typename ValueType>
    Add<ValueType> getIdentity(storm::expressions::Variable const& variable) const;

    /*!
     * Retrieves a BDD in which an encoding is mapped to true iff the meta variables of each pair encode the same value.
     *
     * @param variablePairs The variable pairs for which to compute the identity.
     * @param restrictToFirstRange If set, the identity will be restricted to the legal range of the first variable.
     */
    Bdd getIdentity(std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& variablePairs,
                    bool restrictToFirstRange = true) const;

    /*!
     * Retrieves a BDD in which an encoding is mapped to true iff the two meta variables encode the same value.
     *
     * @param first The first meta variable in the identity.
     * @param second The second meta variable in the identity.
     * @param restrictToFirstRange If set, the identity will be restricted to the legal range of the first variable.
     */
    Bdd getIdentity(storm::expressions::Variable const& first, storm::expressions::Variable const& second, bool restrictToFirstRange = true) const;

    /*!
     * Retrieves a BDD that is the cube of the variables representing the given meta variable.
     *
     * @param variable The expression variable associated with the meta variable.
     * @return The cube of the meta variable.
     */
    Bdd getCube(storm::expressions::Variable const& variable) const;

    /*!
     * Retrieves a BDD that is the cube of the variables representing the given meta variables.
     *
     * @param variables The expression variables associated with the meta variables.
     * @return The cube of the meta variables.
     */
    Bdd getCube(std::set<storm::expressions::Variable> const& variables) const;

    /*!
     * Clones the given meta variable and optionally changes the number of layers of the variable.
     *
     * @param variable The variable to clone.
     * @param newVariableName The name of the variable to create.
     * @param numberOfLayers The number of layers of the variable to create.
     */
    std::vector<storm::expressions::Variable> cloneVariable(storm::expressions::Variable const& variable, std::string const& newVariableName,
                                                            boost::optional<uint64_t> const& numberOfLayers = boost::none);

    /*!
     * Adds an integer meta variable with the given range with two layers (a 'normal' and a 'primed' one).
     *
     * @param variableName The name of the new variable.
     * @param low The lowest value of the range of the variable.
     * @param high The highest value of the range of the variable.
     */
    std::pair<storm::expressions::Variable, storm::expressions::Variable> addMetaVariable(
        std::string const& variableName, int_fast64_t low, int_fast64_t high,
        boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position = boost::none);

    /*!
     * Creates a meta variable with the given number of layers.
     *
     * @param variableName The name of the variable.
     * @param numberOfLayers The number of layers of this variable (must be greater or equal 1).
     */
    std::vector<storm::expressions::Variable> addMetaVariable(
        std::string const& variableName, int_fast64_t low, int_fast64_t high, uint64_t numberOfLayers,
        boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position = boost::none);

    /*!
     * Creates a meta variable with the given number of layers.
     *
     * @param variableName The name of the variable.
     * @param numberOfLayers The number of layers of this variable (must be greater or equal 1).
     */
    std::vector<storm::expressions::Variable> addBitVectorMetaVariable(
        std::string const& variableName, uint64_t bits, uint64_t numberOfLayers,
        boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position = boost::none);

    /*!
     * Adds a boolean meta variable with two layers (a 'normal' and a 'primed' one).
     *
     * @param variableName The name of the new variable.
     */
    std::pair<storm::expressions::Variable, storm::expressions::Variable> addMetaVariable(
        std::string const& variableName, boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position = boost::none);

    /*!
     * Creates a meta variable with the given number of layers.
     *
     * @param variableName The name of the variable.
     * @param numberOfLayers The number of layers of this variable (must be greater or equal 1).
     */
    std::vector<storm::expressions::Variable> addMetaVariable(
        std::string const& variableName, uint64_t numberOfLayers,
        boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position = boost::none);

    /*!
     * Retrieves the names of all meta variables that have been added to the manager.
     *
     * @return The set of all meta variable names of the manager.
     */
    std::set<std::string> getAllMetaVariableNames() const;

    /*!
     * Retrieves the number of meta variables that are contained in this manager.
     *
     * @return The number of meta variables contained in this manager.
     */
    std::size_t getNumberOfMetaVariables() const;

    /*!
     * Retrieves whether the given meta variable name is already in use.
     *
     * @param variableName The name of the variable.
     * @return True if the given meta variable name is managed by this manager.
     */
    bool hasMetaVariable(std::string const& variableName) const;

    /*!
     * Retrieves the given meta variable by name.
     *
     * @param variableName The name of the variable.
     * @return The meta variable.
     */
    storm::expressions::Variable getMetaVariable(std::string const& variableName) const;

    /*!
     * Checks whether this manager supports the ordered insertion of variables, i.e. inserting variables at
     * positions between already existing variables.
     *
     * @return True iff the manager supports ordered insertion.
     */
    bool supportsOrderedInsertion() const;

    /*!
     * Sets whether dynamic reordering is allowed for the DDs managed by this manager (if supported).
     *
     * @param value If set to true, dynamic reordering is allowed and forbidden otherwise.
     */
    void allowDynamicReordering(bool value);

    /*!
     * Retrieves whether dynamic reordering is currently allowed (if supported).
     *
     * @return True iff dynamic reordering is currently allowed.
     */
    bool isDynamicReorderingAllowed() const;

    /*!
     * Triggers a reordering of the DDs managed by this manager (if supported).
     */
    void triggerReordering();

    /*!
     * Retrieves the meta variable with the given name if it exists.
     *
     * @param variable The expression variable associated with the meta variable.
     * @return The corresponding meta variable.
     */
    DdMetaVariable const& getMetaVariable(storm::expressions::Variable const& variable) const;

    /*!
     * Retrieves the set of meta variables contained in the DD.
     *
     * @return All contained meta variables.
     */
    std::set<storm::expressions::Variable> getAllMetaVariables() const;

    /*!
     * Retrieves the (sorted) list of the variable indices of the DD variables given by the meta variable set.
     *
     * @return The sorted list of variable indices.
     */
    std::vector<uint_fast64_t> getSortedVariableIndices() const;

    /*!
     * Retrieves the (sorted) list of the variable indices of the DD variables given by the meta variable set.
     *
     * @param metaVariables The set of meta variables for which to retrieve the index list.
     * @return The sorted list of variable indices.
     */
    std::vector<uint_fast64_t> getSortedVariableIndices(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Retrieves the internal DD manager of the given backend. For code that is specific to one backend.
     * Throws if the manager belongs to another backend.
     *
     * @return The internal DD manager.
     */
    template<DdType T>
    InternalDdManager<T>& getInternalDdManager() const {
        return get<T>().getInternalDdManager();
    }

    /*!
     * Performs a debug check if available.
     */
    void debugCheck() const;

    /*!
     * All code that manipulates DDs shall be called through this function.
     * This is generally needed to set up the correct context.
     * Specifically for sylvan, this is required to make sure that DD-manipulating code is executed as a LACE task.
     * Example usage: `manager->execute([&]() { bar = foo(arg1,arg2); }`
     *
     * @param f the function that is executed
     */
    void execute(std::function<void()> const& f) const;

   private:
    /*!
     * Creates an empty manager without any meta variables.
     *
     * @param type The DD library to use.
     * @param env The environment providing the settings for the DD library (e.g. Sylvan or CUDD).
     */
    DdManager(DdType type, storm::Environment const& env);

    friend struct detail::Access;

    // The implementation manager that depends on the chosen library.
    detail::ManagerVariant impl_;

    // The handles of the meta variables (created on demand; meta variables are never modified once added).
    mutable std::unordered_map<storm::expressions::Variable, DdMetaVariable> metaVariables_;
};

namespace detail {
template<DdType T>
storm::dd::DdManagerImpl<T> const& unwrap(DdManager const& manager) {
    return manager.template get<T>();
}
}  // namespace detail
template<DdType T>
Bdd::Bdd(DdManager const& ddManager, InternalBdd<T> const& internalBdd, std::set<storm::expressions::Variable> const& containedMetaVariables)
    : Bdd(storm::dd::BddImpl<T>(ddManager.get<T>(), internalBdd, containedMetaVariables), &ddManager) {
    // Intentionally left empty.
}

template<typename ValueType>
template<DdType T>
Add<ValueType>::Add(DdManager const& ddManager, InternalAdd<T, ValueType> const& internalAdd,
                    std::set<storm::expressions::Variable> const& containedMetaVariables)
    : Add(storm::dd::AddImpl<T, ValueType>(ddManager.get<T>(), internalAdd, containedMetaVariables), &ddManager) {
    // Intentionally left empty.
}

}  // namespace dd
}  // namespace storm
