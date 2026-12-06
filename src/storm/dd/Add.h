#pragma once

#include <map>
#include <ostream>
#include <set>
#include <vector>

#include "storm/dd/AddIterator.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/Handle.h"
#include "storm/dd/impl/AddImpl.h"
#include "storm/storage/SparseMatrix.h"

namespace storm {
namespace dd {
class Odd;

/*!
 * An ADD over the given value type of a backend that is chosen at runtime. Handles of different backends must not be mixed.
 * Every method forwards to the implementation (AddImpl) of the backend the handle holds.
 */
template<typename ValueType>
class Add {
   public:
    // Instantiate all copy/move constructors/assignments with the default implementation.
    Add() = default;
    Add(Add<ValueType> const& other) = default;
    Add& operator=(Add<ValueType> const& other) = default;
    Add(Add<ValueType>&& other) = default;
    Add& operator=(Add<ValueType>&& other) = default;

    /*!
     * Creates a handle for the given implementation ADD.
     *
     * @param impl The implementation ADD of one of the backends.
     * @param manager The manager responsible for this DD.
     */
    template<DdType T>
    Add(storm::dd::AddImpl<T, ValueType> impl, DdManager const* manager) : manager_(manager), impl_(std::move(impl)) {
        // Intentionally left empty.
    }

    /*!
     * Creates an ADD from the given internal ADD of the manager's backend. For code that is specific to one backend.
     *
     * @param ddManager The manager responsible for this DD.
     * @param internalAdd The internal ADD to store.
     * @param containedMetaVariables The meta variables that appear in the DD.
     */
    template<DdType T>
    Add(DdManager const& ddManager, InternalAdd<T, ValueType> const& internalAdd, std::set<storm::expressions::Variable> const& containedMetaVariables);

    /*!
     * Retrieves the backend of this DD.
     *
     * @return The DD library of the backend.
     */
    DdType getDdType() const;

    /*!
     * Retrieves the implementation ADD of the given backend.
     * Throws if the handle belongs to another backend.
     *
     * @return The implementation ADD.
     */
    template<DdType T>
    storm::dd::AddImpl<T, ValueType> const& get() const {
        auto const* result = std::get_if<storm::dd::AddImpl<T, ValueType>>(&impl_);
        STORM_LOG_THROW(result != nullptr, storm::exceptions::InvalidArgumentException, "The ADD belongs to a different DD library.");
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
     * Builds an ADD representing the given vector.
     *
     * @param ddManager The manager responsible for the ADD.
     * @param values The vector that is to be represented by the ADD.
     * @param odd The ODD used for the translation.
     * @param metaVariables The meta variables used for the translation.
     * @return The resulting ADD.
     */
    static Add<ValueType> fromVector(DdManager const& ddManager, std::vector<ValueType> const& values, Odd const& odd,
                                     std::set<storm::expressions::Variable> const& metaVariables);

    /*!
     * Retrieves whether the two DDs represent the same function.
     *
     * @param other The DD that is to be compared with the current one.
     * @return True if the DDs represent the same function.
     */
    bool operator==(Add<ValueType> const& other) const;

    /*!
     * Retrieves whether the two DDs represent different functions.
     *
     * @param other The DD that is to be compared with the current one.
     * @return True if the DDs represent the different functions.
     */
    bool operator!=(Add<ValueType> const& other) const;

    /*!
     * Adds the two ADDs.
     *
     * @param other The ADD to add to the current one.
     * @return The result of the addition.
     */
    Add<ValueType> operator+(Add<ValueType> const& other) const;

    /*!
     * Adds the given ADD to the current one.
     *
     * @param other The ADD to add to the current one.
     * @return A reference to the current ADD after the operation.
     */
    Add<ValueType>& operator+=(Add<ValueType> const& other);

    /*!
     * Multiplies the two ADDs.
     *
     * @param other The ADD to multiply with the current one.
     * @return The result of the multiplication.
     */
    Add<ValueType> operator*(Add<ValueType> const& other) const;

    /*!
     * Multiplies the given ADD with the current one and assigns the result to the current ADD.
     *
     * @param other The ADD to multiply with the current one.
     * @return A reference to the current ADD after the operation.
     */
    Add<ValueType>& operator*=(Add<ValueType> const& other);

    /*!
     * Subtracts the given ADD from the current one.
     *
     * @param other The ADD to subtract from the current one.
     * @return The result of the subtraction.
     */
    Add<ValueType> operator-(Add<ValueType> const& other) const;

    /*!
     * Subtracts the ADD from the constant zero function.
     *
     * @return The resulting function represented as an ADD.
     */
    Add<ValueType> operator-() const;

    /*!
     * Subtracts the given ADD from the current one and assigns the result to the current ADD.
     *
     * @param other The ADD to subtract from the current one.
     * @return A reference to the current ADD after the operation.
     */
    Add<ValueType>& operator-=(Add<ValueType> const& other);

    /*!
     * Divides the current ADD by the given one.
     *
     * @param other The ADD by which to divide the current one.
     * @return The result of the division.
     */
    Add<ValueType> operator/(Add<ValueType> const& other) const;

    /*!
     * Divides the current ADD by the given one and assigns the result to the current ADD.
     *
     * @param other The ADD by which to divide the current one.
     * @return A reference to the current ADD after the operation.
     */
    Add<ValueType>& operator/=(Add<ValueType> const& other);

    /*!
     * Retrieves the function that maps all evaluations to one that have identical function values.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Bdd equals(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one that have distinct function values.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Bdd notEquals(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are less
     * than the one in the given ADD.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Bdd less(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are less or
     * equal than the one in the given ADD.
     *
     * @param other The DD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Bdd lessOrEqual(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are greater
     * than the one in the given ADD.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Bdd greater(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are greater
     * or equal than the one in the given ADD.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Bdd greaterOrEqual(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that represents the current ADD to the power of the given ADD.
     *
     * @other The exponent function (given as an ADD).
     * @retur The resulting ADD.
     */
    Add<ValueType> pow(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that represents the current ADD modulo the given ADD.
     *
     * @other The modul function (given as an ADD).
     * @retur The resulting ADD.
     */
    Add<ValueType> mod(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that represents the logarithm of the current ADD to the bases given by the second
     * ADD.
     *
     * @other The base function (given as an ADD).
     * @retur The resulting ADD.
     */
    Add<ValueType> logxy(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that floors all values in the current ADD.
     *
     * @retur The resulting ADD.
     */
    Add<ValueType> floor() const;

    /*!
     * Retrieves the function that ceils all values in the current ADD.
     *
     * @retur The resulting ADD.
     */
    Add<ValueType> ceil() const;

    /*!
     * Retrieves the function that sharpens all values in the current ADD with the Kwek-Mehlhorn algorithm.
     * Only available for backends that support rational numbers and ADDs over doubles or rational numbers (throws otherwise).
     *
     * @return The resulting ADD.
     */
    Add<storm::RationalNumber> sharpenKwekMehlhorn(uint64_t precision) const;

    /*!
     * Retrieves the function that maps all evaluations to the minimum of the function values of the two ADDs.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Add<ValueType> minimum(Add<ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to the maximum of the function values of the two ADDs.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    Add<ValueType> maximum(Add<ValueType> const& other) const;

    /*!
     * Replaces the leaves in this MTBDD, converting them to double if possible, and -1.0 else.
     *
     * @return The resulting function represented as an ADD.
     */
    template<typename TargetValueType>
    Add<TargetValueType> toValueType() const;

    /*!
     * Sum-abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Add<ValueType> sumAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Min-abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Add<ValueType> minAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Similar to <code>minAbstract</code>, but does not abstract from the variables but rather picks a
     * valuation of each of the meta variables "to abstract from" such that for this valuation, there exists a
     * valuation (of the other variables) that make the function evaluate to the minimal value.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Bdd minAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Max-abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Add<ValueType> maxAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Similar to <code>maxAbstract</code>, but does not abstract from the variables but rather picks a
     * valuation of each of the meta variables "to abstract from" such that for this valuation, there exists a
     * valuation (of the other variables) that make the function evaluate to the maximal value.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    Bdd maxAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Checks whether the current and the given ADD represent the same function modulo some given precision.
     *
     * @param other The ADD with which to compare.
     * @param precision An upper bound on the maximal difference between any two function values that is to be
     * tolerated.
     * @param relative If set to true, not the absolute values have to be within the precision, but the relative
     * values.
     */
    bool equalModuloPrecision(Add<ValueType> const& other, ValueType const& precision, bool relative = true) const;

    /*!
     * Renames the given meta variables in the ADD. The number of the underlying DD variables of the both meta
     * variable sets needs to agree.
     *
     * @param from The meta variables to be renamed. The current ADD needs to contain all these meta variables.
     * @param to The meta variables that are the target of the renaming process. The current ADD must not contain
     * any of these meta variables.
     * @return The resulting ADD.
     */
    Add<ValueType> renameVariables(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const;

    /*!
     * Renames the given meta variables in the ADD. The number of the underlying DD variables of the meta
     * variable set needs to be at least as large as the meta variable set. If the amount of variables coincides,
     * this operation coincides with renameVariables. Otherwise, it first abstracts from the superfluous variables
     * and then performs the renaming.
     *
     * @param from The meta variables to be renamed. The current ADD needs to contain all these meta variables.
     * @param to The meta variables that are the target of the renaming process. The current ADD must not contain
     * any of these meta variables.
     * @return The resulting ADD.
     */
    Add<ValueType> renameVariablesAbstract(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const;

    /*!
     * Swaps the given pairs of meta variables in the ADD. The pairs of meta variables must be guaranteed to have
     * the same number of underlying ADD variables.
     *
     * @param metaVariablePairs A vector of meta variable pairs that are to be swapped for one another.
     * @return The resulting ADD.
     */
    Add<ValueType> swapVariables(std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const;

    /*!
     * Permutes the given pairs of meta variables in the ADD. The pairs of meta variables must be guaranteed to have
     * the same number of underlying ADD variables. The first component of the i-th entry is substituted by the second component.
     *
     * @param metaVariablePairs A vector of meta variable pairs that are to be permuted.
     * @return The resulting ADD.
     */
    Add<ValueType> permuteVariables(std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const;

    /*!
     * Multiplies the current ADD (representing a matrix) with the given matrix by summing over the given meta
     * variables.
     *
     * @param otherMatrix The matrix with which to multiply.
     * @param summationMetaVariables The names of the meta variables over which to sum during the matrix-matrix multiplication.
     * @return An ADD representing the result of the matrix-matrix multiplication.
     */
    Add<ValueType> multiplyMatrix(Add<ValueType> const& otherMatrix, std::set<storm::expressions::Variable> const& summationMetaVariables) const;

    /*!
     * Multiplies the current ADD (representing a matrix) with the given matrix (given by a BDD) by summing over
     * the given meta variables.
     *
     * @param otherMatrix The matrix with which to multiply.
     * @param summationMetaVariables The names of the meta variables over which to sum during the matrix-matrix multiplication.
     * @return An ADD representing the result of the matrix-matrix multiplication.
     */
    Add<ValueType> multiplyMatrix(Bdd const& otherMatrix, std::set<storm::expressions::Variable> const& summationMetaVariables) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value strictly
     * larger than the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    Bdd greater(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value larger or equal
     * to the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    Bdd greaterOrEqual(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value strictly
     * lower than the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    Bdd less(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value less or equal
     * to the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    Bdd lessOrEqual(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value unequal to
     * zero are mapped to one and all others to zero.
     *
     * @return The resulting DD.
     */
    Bdd notZero() const;

    /*!
     * Computes the constraint of the current ADD with the given constraint. That is, the function value of the
     * resulting ADD will be the same as the current ones for all assignments mapping to one in the constraint
     * and may be different otherwise.
     *
     * @param constraint The constraint to use for the operation.
     * @return The resulting ADD.
     */
    Add<ValueType> constrain(Add<ValueType> const& constraint) const;

    /*!
     * Computes the restriction of the current ADD with the given constraint. That is, the function value of the
     * resulting DD will be the same as the current ones for all assignments mapping to one in the constraint
     * and may be different otherwise.
     *
     * @param constraint The constraint to use for the operation.
     * @return The resulting ADD.
     */
    Add<ValueType> restrict(Add<ValueType> const& constraint) const;

    /*!
     * Retrieves the support of the current ADD.
     *
     * @return The support represented as a BDD.
     */
    Bdd getSupport() const;

    /*!
     * Retrieves the number of encodings that are mapped to a non-zero value.
     *
     * @return The number of encodings that are mapped to a non-zero value.
     */
    uint_fast64_t getNonZeroCount() const;

    /*!
     * Retrieves the number of leaves of the ADD.
     *
     * @return The number of leaves of the ADD.
     */
    uint_fast64_t getLeafCount() const;

    /*!
     * Retrieves the number of nodes necessary to represent the DD.
     *
     * @return The number of nodes in this DD.
     */
    uint_fast64_t getNodeCount() const;

    /*!
     * Retrieves the lowest function value of any encoding.
     *
     * @return The lowest function value of any encoding.
     */
    ValueType getMin() const;

    /*!
     * Retrieves the highest function value of any encoding.
     *
     * @return The highest function value of any encoding.
     */
    ValueType getMax() const;

    /*!
     * Sets the function values of all encodings that have the given value of the meta variable to the given
     * target value.
     *
     * @param metaVariable The meta variable that has to be equal to the given value.
     * @param variableValue The value that the meta variable is supposed to have. This must be within the range
     * of the meta variable.
     * @param targetValue The new function value of the modified encodings.
     */
    void setValue(storm::expressions::Variable const& metaVariable, int_fast64_t variableValue, ValueType const& targetValue);

    /*!
     * Sets the function values of all encodings that have the given values of the two meta variables to the
     * given target value.
     *
     * @param metaVariable1 The first meta variable that has to be equal to the first given
     * value.
     * @param variableValue1 The value that the first meta variable is supposed to have. This must be within the
     * range of the meta variable.
     * @param metaVariable2 The second meta variable that has to be equal to the second given
     * value.
     * @param variableValue2 The value that the second meta variable is supposed to have. This must be within
     * the range of the meta variable.
     * @param targetValue The new function value of the modified encodings.
     */
    void setValue(storm::expressions::Variable const& metaVariable1, int_fast64_t variableValue1, storm::expressions::Variable const& metaVariable2,
                  int_fast64_t variableValue2, ValueType const& targetValue);

    /*!
     * Sets the function values of all encodings that have the given values of the given meta variables to the
     * given target value.
     *
     * @param metaVariableToValueMap A mapping of meta variables to the values they are supposed to have. All
     * values must be within the range of the respective meta variable.
     * @param targetValue The new function value of the modified encodings.
     */
    void setValue(std::map<storm::expressions::Variable, int_fast64_t> const& metaVariableToValueMap = std::map<storm::expressions::Variable, int_fast64_t>(),
                  ValueType const& targetValue = 0);

    /*!
     * Retrieves the value of the function when all meta variables are assigned the values of the given mapping.
     * Note that the mapping must specify values for all meta variables contained in the DD.
     *
     * @param metaVariableToValueMap A mapping of meta variables to their values.
     * @return The value of the function evaluated with the given input.
     */
    ValueType getValue(
        std::map<storm::expressions::Variable, int_fast64_t> const& metaVariableToValueMap = std::map<storm::expressions::Variable, int_fast64_t>()) const;

    /*!
     * Retrieves whether this ADD represents the constant one function.
     *
     * @return True if this ADD represents the constant one function.
     */
    bool isOne() const;

    /*!
     * Retrieves whether this ADD represents the constant zero function.
     *
     * @return True if this ADD represents the constant zero function.
     */
    bool isZero() const;

    /*!
     * Retrieves whether this ADD represents a constant function.
     *
     * @return True if this ADD represents a constants function.
     */
    bool isConstant() const;

    uint_fast64_t getIndex() const;

    uint_fast64_t getLevel() const;

    /*!
     * Converts the ADD to a vector.
     *
     * @return The vector that is represented by this ADD.
     */
    std::vector<ValueType> toVector() const;

    /*!
     * Converts the ADD to a vector. The given offset-labeled DD is used to determine the correct row of
     * each entry.
     *
     * @param rowOdd The ODD used for determining the correct row.
     * @return The vector that is represented by this ADD.
     */
    std::vector<ValueType> toVector(storm::dd::Odd const& rowOdd) const;

    /*!
     * Converts the ADD to a row-grouped vector while respecting the row group sizes of the provided matrix.
     * That is, if the vector has a zero entry for some row in a row group for which the matrix has a non-zero
     * row, the value at the vector will be correctly set to zero.
     * @note: This function assumes that the meta variables used to distinguish different row groups
     *        are at the very top of the ADD.
     * @note: The order of the rows within the groups could be inconsistent with the order obtained by other toMatrix/toVector methods.
     *
     * @param matrix The symbolic matrix whose row group sizes to respect.
     * @param rowGroupIndices A vector specifying the sizes of the row groups.
     * @param rowMetaVariables The meta variables that encode the rows of the matrix.
     * @param columnMetaVariables The meta variables that encode the columns of the matrix.
     * @param groupMetaVariables The meta variables that are used to distinguish different row groups.
     * @param rowOdd The ODD used for determining the correct row.
     * @return The matrix that is represented by this ADD and a vector corresponding to the symbolic vector
     * (if it was given).
     * @return The vector that is represented by this ADD.
     */
    std::vector<ValueType> toVector(storm::dd::Add<ValueType> const& matrix, std::vector<uint_fast64_t> const& rowGroupIndices,
                                    std::set<storm::expressions::Variable> const& rowMetaVariables,
                                    std::set<storm::expressions::Variable> const& columnMetaVariables,
                                    std::set<storm::expressions::Variable> const& groupMetaVariables, storm::dd::Odd const& rowOdd) const;

    /*!
     * Converts the ADD to a (sparse) matrix. All contained non-primed variables are assumed to encode the
     * row, whereas all primed variables are assumed to encode the column.
     *
     * @return The matrix that is represented by this ADD.
     */
    storm::storage::SparseMatrix<ValueType> toMatrix() const;

    /*!
     * Converts the ADD to a (sparse) matrix. All contained non-primed variables are assumed to encode the
     * row, whereas all primed variables are assumed to encode the column. The given offset-labeled DDs are used
     * to determine the correct row and column, respectively, for each entry.
     *
     * @param rowOdd The ODD used for determining the correct row.
     * @param columnOdd The ODD used for determining the correct column.
     * @return The matrix that is represented by this ADD.
     */
    storm::storage::SparseMatrix<ValueType> toMatrix(storm::dd::Odd const& rowOdd, storm::dd::Odd const& columnOdd) const;

    /*!
     * Converts the ADD to a (sparse) matrix. The given offset-labeled DDs are used to determine the
     * correct row and column, respectively, for each entry.
     *
     * @param rowMetaVariables The meta variables that encode the rows of the matrix.
     * @param columnMetaVariables The meta variables that encode the columns of the matrix.
     * @param rowOdd The ODD used for determining the correct row.
     * @param columnOdd The ODD used for determining the correct column.
     * @return The matrix that is represented by this ADD.
     */
    storm::storage::SparseMatrix<ValueType> toMatrix(std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                     std::set<storm::expressions::Variable> const& columnMetaVariables, storm::dd::Odd const& rowOdd,
                                                     storm::dd::Odd const& columnOdd) const;

    /*!
     * Converts the ADD to a row-grouped (sparse) matrix. The given offset-labeled DDs are used to
     * determine the correct row and column, respectively, for each entry. Note: this function assumes that
     * the meta variables used to distinguish different row groups are at the very top of the ADD.
     * @note: The order of the rows within the groups could be inconsistent with the order obtained by other toMatrix/toVector methods.
     *
     * @param groupMetaVariables The meta variables that are used to distinguish different row groups.
     * @param rowOdd The ODD used for determining the correct row.
     * @param columnOdd The ODD used for determining the correct column.
     * @return The matrix that is represented by this ADD.
     */
    storm::storage::SparseMatrix<ValueType> toMatrix(std::set<storm::expressions::Variable> const& groupMetaVariables, storm::dd::Odd const& rowOdd,
                                                     storm::dd::Odd const& columnOdd) const;

    /*!
     * Converts the ADD to a row-grouped (sparse) matrix. The given offset-labeled DDs are used to determine the
     * correct row and column, respectively, for each entry. If requested, it builds a labeling of the rows
     * that is derived from the group variable encodings. Note: this function assumes that the meta variables
     * used to distinguish different row groups are at the very top of the ADD.
     * @note: The order of the rows within the groups could be inconsistent with the order obtained by other toMatrix/toVector methods.
     *
     * @param rowMetaVariables The meta variables that encode the rows of the matrix.
     * @param columnMetaVariables The meta variables that encode the columns of the matrix.
     * @param groupMetaVariables The meta variables that are used to distinguish different row groups.
     * @param rowOdd The ODD used for determining the correct row.
     * @param columnOdd The ODD used for determining the correct column.
     * @param buildLabeling If false, no labeling vector is built.
     * @return The matrix that is represented by this ADD and a vector corresponding to row labeling
     * (if requested).
     */
    struct MatrixAndLabeling {
        MatrixAndLabeling() = default;

        MatrixAndLabeling(storm::storage::SparseMatrix<ValueType> const& matrix) : matrix(matrix) {
            // Intentionally left empty.
        }

        MatrixAndLabeling(storm::storage::SparseMatrix<ValueType>&& matrix) : matrix(std::move(matrix)) {
            // Intentionally left empty.
        }

        storm::storage::SparseMatrix<ValueType> matrix;
        std::vector<std::vector<uint64_t>> labelings;
    };

    MatrixAndLabeling toLabeledMatrix(
        std::set<storm::expressions::Variable> const& rowMetaVariables, std::set<storm::expressions::Variable> const& columnMetaVariables,
        std::set<storm::expressions::Variable> const& groupMetaVariables, storm::dd::Odd const& rowOdd, storm::dd::Odd const& columnOdd,
        std::vector<std::set<storm::expressions::Variable>> const& labelMetaVariables = std::vector<std::set<storm::expressions::Variable>>()) const;

    /*!
     * Converts the ADD to a row-grouped (sparse) matrix and the given vector to a row-grouped vector.
     * The given offset-labeled DDs are used to determine the correct row and column, respectively, for each
     * entry. Note: this function assumes that the meta variables used to distinguish different row groups are
     * at the very top of the ADD.
     * @note: The order of the rows within the groups could be inconsistent with the order obtained by other toMatrix/toVector methods.
     *
     * @param vector The symbolic vector to convert.
     * @param groupMetaVariables The meta variables that are used to distinguish different row groups.
     * @param rowOdd The ODD used for determining the correct row.
     * @param columnOdd The ODD used for determining the correct column.
     * @return The matrix that is represented by this ADD.
     */
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<ValueType>> toMatrixVector(storm::dd::Add<ValueType> const& vector,
                                                                                              std::set<storm::expressions::Variable> const& groupMetaVariables,
                                                                                              storm::dd::Odd const& rowOdd,
                                                                                              storm::dd::Odd const& columnOdd) const;
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<ValueType>> toMatrixVector(
        std::vector<uint_fast64_t>&& rowGroupSizes, storm::dd::Add<ValueType> const& vector, std::set<storm::expressions::Variable> const& rowMetaVariables,
        std::set<storm::expressions::Variable> const& columnMetaVariables, std::set<storm::expressions::Variable> const& groupMetaVariables,
        storm::dd::Odd const& rowOdd, storm::dd::Odd const& columnOdd) const;

    /*!
     * Converts the ADD to a row-grouped (sparse) matrix and the given vectors to row-grouped vectors.
     * The given offset-labeled DDs are used to determine the correct row and column, respectively, for each
     * entry. Note: this function assumes that the meta variables used to distinguish different row groups are
     * at the very top of the ADD.
     * @note: The order of the rows within the groups could be inconsistent with the order obtained by other toMatrix/toVector methods.
     *
     * @param vectors The symbolic vectors to convert.
     * @param groupMetaVariables The meta variables that are used to distinguish different row groups.
     * @param rowOdd The ODD used for determining the correct row.
     * @param columnOdd The ODD used for determining the correct column.
     * @return The matrix that is represented by this ADD.
     */
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<std::vector<ValueType>>> toMatrixVectors(
        std::vector<storm::dd::Add<ValueType>> const& vectors, std::set<storm::expressions::Variable> const& groupMetaVariables, storm::dd::Odd const& rowOdd,
        storm::dd::Odd const& columnOdd) const;
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<std::vector<ValueType>>> toMatrixVectors(
        std::vector<uint_fast64_t>&& rowGroupSizes, std::vector<storm::dd::Add<ValueType>> const& vectors,
        std::set<storm::expressions::Variable> const& rowMetaVariables, std::set<storm::expressions::Variable> const& columnMetaVariables,
        std::set<storm::expressions::Variable> const& groupMetaVariables, storm::dd::Odd const& rowOdd, storm::dd::Odd const& columnOdd) const;

    /*!
     * Exports the DD to the given file in the dot format.
     *
     * @param filename The name of the file to which the DD is to be exported.
     */
    void exportToDot(std::string const& filename, bool showVariablesIfPossible = true) const;

    void exportToText(std::string const& filename) const;

    /*!
     * Retrieves an iterator that points to the first meta variable assignment with a non-zero function value.
     *
     * @param enumerateDontCareMetaVariables If set to true, all meta variable assignments are enumerated, even
     * if a meta variable does not at all influence the function value.
     * @return An iterator that points to the first meta variable assignment with a non-zero function value.
     */
    AddIterator<ValueType> begin(bool enumerateDontCareMetaVariables = true) const;

    /*!
     * Retrieves an iterator that points past the end of the container.
     *
     * @return An iterator that points past the end of the container.
     */
    AddIterator<ValueType> end() const;

    template<typename ValueTypePrime>
    friend std::ostream& operator<<(std::ostream& out, Add<ValueTypePrime> const& add);

    /*!
     * Converts the ADD to a BDD by mapping all values unequal to zero to 1. This effectively does the same as
     * a call to notZero().
     *
     * @return The corresponding BDD.
     */
    Bdd toBdd() const;

    /*!
     * Creates an ODD based on the current ADD.
     *
     * @return The corresponding ODD.
     */
    Odd createOdd() const;

    /*!
     * Retrieves the internal ADD of the given backend. For code that is specific to one backend.
     * Throws if the handle belongs to another backend.
     */
    template<DdType T>
    InternalAdd<T, ValueType> const& getInternalAdd() const {
        return get<T>().getInternalAdd();
    }

   private:
    friend struct detail::Access;

    // The manager responsible for this DD.
    DdManager const* manager_ = nullptr;

    // The implementation ADD that depends on the chosen library.
    detail::AddVariant<ValueType> impl_;
};

namespace detail {
template<DdType T, typename ValueType>
storm::dd::AddImpl<T, ValueType> const& unwrap(Add<ValueType> const& add) {
    return add.template get<T>();
}

template<DdType T, typename ValueType>
std::vector<storm::dd::AddImpl<T, ValueType>> unwrap(std::vector<Add<ValueType>> const& adds) {
    std::vector<storm::dd::AddImpl<T, ValueType>> result;
    result.reserve(adds.size());
    for (auto const& add : adds) {
        result.push_back(add.template get<T>());
    }
    return result;
}

template<DdType T, typename ValueType>
struct Lift<storm::dd::AddImpl<T, ValueType>> {
    static Add<ValueType> apply(storm::dd::AddImpl<T, ValueType>&& add, DdManager const* manager) {
        return Add<ValueType>(std::move(add), manager);
    }
    static Add<ValueType> apply(storm::dd::AddImpl<T, ValueType> const& add, DdManager const* manager) {
        return Add<ValueType>(add, manager);
    }
};
}  // namespace detail
}  // namespace dd
}  // namespace storm
