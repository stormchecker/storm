#pragma once

#include <map>

#include "storm/dd/DdType.h"
#include "storm/dd/InternalAdd.h"
#include "storm/dd/InternalDdManager.h"
#include "storm/dd/Odd.h"
#include "storm/dd/backend/BackendTraits.h"
#include "storm/dd/cudd/CuddAddIterator.h"
#include "storm/dd/cudd/InternalCuddAdd.h"
#include "storm/dd/impl/Dd.h"
#include "storm/dd/sylvan/InternalSylvanAdd.h"
#include "storm/dd/sylvan/SylvanAddIterator.h"
#include "storm/storage/SparseMatrix.h"

namespace storm {
namespace dd {
template<DdType LibraryType>
class BddImpl;

template<DdType LibraryType, typename ValueType>
class AddIteratorImpl;

namespace bisimulation {
template<DdType LibraryType, typename ValueType>
class InternalSignatureRefiner;
}

/*!
 * Whether the Kwek-Mehlhorn sharpening is available: the backend has to support rational numbers and the ADD has to be over doubles or rational numbers.
 */
template<DdType LibraryType, typename ValueType>
inline constexpr bool SupportsSharpening = BackendTraits<LibraryType>::template supportsValueType<storm::RationalNumber> &&
                                           (std::is_same_v<ValueType, double> || std::is_same_v<ValueType, storm::RationalNumber>);

template<DdType LibraryType, typename ValueType = double>
class AddImpl : public Dd<LibraryType> {
   public:
    friend class DdManagerImpl<LibraryType>;
    friend class BddImpl<LibraryType>;

    template<DdType LibraryTypePrime, typename ValueTypePrime>
    friend class AddImpl;
    template<typename OtherValueType>
    friend class Add;

    friend class bisimulation::InternalSignatureRefiner<LibraryType, ValueType>;

    // Instantiate all copy/move constructors/assignments with the default implementation.
    AddImpl() = default;
    AddImpl(AddImpl<LibraryType, ValueType> const& other) = default;
    AddImpl& operator=(AddImpl<LibraryType, ValueType> const& other) = default;
    AddImpl(AddImpl<LibraryType, ValueType>&& other) = default;
    AddImpl& operator=(AddImpl<LibraryType, ValueType>&& other) = default;

    /*!
     * Builds an ADD representing the given vector.
     *
     * @param ddManager The manager responsible for the ADD.
     * @param values The vector that is to be represented by the ADD.
     * @param odd The ODD used for the translation.
     * @param metaVariables The meta variables used for the translation.
     * @return The resulting ADD.
     */
    static AddImpl<LibraryType, ValueType> fromVector(DdManagerImpl<LibraryType> const& ddManager, std::vector<ValueType> const& values, Odd const& odd,
                                                      std::set<storm::expressions::Variable> const& metaVariables);

    /*!
     * Retrieves whether the two DDs represent the same function.
     *
     * @param other The DD that is to be compared with the current one.
     * @return True if the DDs represent the same function.
     */
    bool operator==(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves whether the two DDs represent different functions.
     *
     * @param other The DD that is to be compared with the current one.
     * @return True if the DDs represent the different functions.
     */
    bool operator!=(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Adds the two ADDs.
     *
     * @param other The ADD to add to the current one.
     * @return The result of the addition.
     */
    AddImpl<LibraryType, ValueType> operator+(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Adds the given ADD to the current one.
     *
     * @param other The ADD to add to the current one.
     * @return A reference to the current ADD after the operation.
     */
    AddImpl<LibraryType, ValueType>& operator+=(AddImpl<LibraryType, ValueType> const& other);

    /*!
     * Multiplies the two ADDs.
     *
     * @param other The ADD to multiply with the current one.
     * @return The result of the multiplication.
     */
    AddImpl<LibraryType, ValueType> operator*(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Multiplies the given ADD with the current one and assigns the result to the current ADD.
     *
     * @param other The ADD to multiply with the current one.
     * @return A reference to the current ADD after the operation.
     */
    AddImpl<LibraryType, ValueType>& operator*=(AddImpl<LibraryType, ValueType> const& other);

    /*!
     * Subtracts the given ADD from the current one.
     *
     * @param other The ADD to subtract from the current one.
     * @return The result of the subtraction.
     */
    AddImpl<LibraryType, ValueType> operator-(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Subtracts the ADD from the constant zero function.
     *
     * @return The resulting function represented as an ADD.
     */
    AddImpl<LibraryType, ValueType> operator-() const;

    /*!
     * Subtracts the given ADD from the current one and assigns the result to the current ADD.
     *
     * @param other The ADD to subtract from the current one.
     * @return A reference to the current ADD after the operation.
     */
    AddImpl<LibraryType, ValueType>& operator-=(AddImpl<LibraryType, ValueType> const& other);

    /*!
     * Divides the current ADD by the given one.
     *
     * @param other The ADD by which to divide the current one.
     * @return The result of the division.
     */
    AddImpl<LibraryType, ValueType> operator/(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Divides the current ADD by the given one and assigns the result to the current ADD.
     *
     * @param other The ADD by which to divide the current one.
     * @return A reference to the current ADD after the operation.
     */
    AddImpl<LibraryType, ValueType>& operator/=(AddImpl<LibraryType, ValueType> const& other);

    /*!
     * Retrieves the function that maps all evaluations to one that have identical function values.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    BddImpl<LibraryType> equals(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one that have distinct function values.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    BddImpl<LibraryType> notEquals(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are less
     * than the one in the given ADD.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    BddImpl<LibraryType> less(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are less or
     * equal than the one in the given ADD.
     *
     * @param other The DD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    BddImpl<LibraryType> lessOrEqual(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are greater
     * than the one in the given ADD.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    BddImpl<LibraryType> greater(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to one whose function value in the first ADD are greater
     * or equal than the one in the given ADD.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    BddImpl<LibraryType> greaterOrEqual(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that represents the current ADD to the power of the given ADD.
     *
     * @other The exponent function (given as an ADD).
     * @retur The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> pow(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that represents the current ADD modulo the given ADD.
     *
     * @other The modul function (given as an ADD).
     * @retur The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> mod(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that represents the logarithm of the current ADD to the bases given by the second
     * ADD.
     *
     * @other The base function (given as an ADD).
     * @retur The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> logxy(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that floors all values in the current ADD.
     *
     * @retur The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> floor() const;

    /*!
     * Retrieves the function that ceils all values in the current ADD.
     *
     * @retur The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> ceil() const;

    /*!
     * Retrieves the function that sharpens all values in the current ADD with the Kwek-Mehlhorn algorithm.
     * Only available if SupportsSharpening holds.
     *
     * @return The resulting ADD.
     */
    AddImpl<LibraryType, storm::RationalNumber> sharpenKwekMehlhorn(uint64_t precision) const
        requires(SupportsSharpening<LibraryType, ValueType>);

    /*!
     * Retrieves the function that maps all evaluations to the minimum of the function values of the two ADDs.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    AddImpl<LibraryType, ValueType> minimum(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Retrieves the function that maps all evaluations to the maximum of the function values of the two ADDs.
     *
     * @param other The ADD with which to perform the operation.
     * @return The resulting function represented as an ADD.
     */
    AddImpl<LibraryType, ValueType> maximum(AddImpl<LibraryType, ValueType> const& other) const;

    /*!
     * Replaces the leaves in this MTBDD, converting them to double if possible, and -1.0 else.
     *
     * @return The resulting function represented as an ADD.
     */
    template<typename TargetValueType>
    typename std::enable_if_t<std::is_same_v<TargetValueType, ValueType>, AddImpl<LibraryType, TargetValueType>> toValueType() const;
    template<typename TargetValueType>
    typename std::enable_if_t<!std::is_same_v<TargetValueType, ValueType>, AddImpl<LibraryType, TargetValueType>> toValueType() const;

    /*!
     * Sum-abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    AddImpl<LibraryType, ValueType> sumAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Min-abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    AddImpl<LibraryType, ValueType> minAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Similar to <code>minAbstract</code>, but does not abstract from the variables but rather picks a
     * valuation of each of the meta variables "to abstract from" such that for this valuation, there exists a
     * valuation (of the other variables) that make the function evaluate to the minimal value.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    BddImpl<LibraryType> minAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Max-abstracts from the given meta variables.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    AddImpl<LibraryType, ValueType> maxAbstract(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Similar to <code>maxAbstract</code>, but does not abstract from the variables but rather picks a
     * valuation of each of the meta variables "to abstract from" such that for this valuation, there exists a
     * valuation (of the other variables) that make the function evaluate to the maximal value.
     *
     * @param metaVariables The meta variables from which to abstract.
     */
    BddImpl<LibraryType> maxAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const;

    /*!
     * Checks whether the current and the given ADD represent the same function modulo some given precision.
     *
     * @param other The ADD with which to compare.
     * @param precision An upper bound on the maximal difference between any two function values that is to be
     * tolerated.
     * @param relative If set to true, not the absolute values have to be within the precision, but the relative
     * values.
     */
    bool equalModuloPrecision(AddImpl<LibraryType, ValueType> const& other, ValueType const& precision, bool relative = true) const;

    /*!
     * Renames the given meta variables in the ADD. The number of the underlying DD variables of the both meta
     * variable sets needs to agree.
     *
     * @param from The meta variables to be renamed. The current ADD needs to contain all these meta variables.
     * @param to The meta variables that are the target of the renaming process. The current ADD must not contain
     * any of these meta variables.
     * @return The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> renameVariables(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const;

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
    AddImpl<LibraryType, ValueType> renameVariablesAbstract(std::set<storm::expressions::Variable> const& from,
                                                            std::set<storm::expressions::Variable> const& to) const;

    /*!
     * Swaps the given pairs of meta variables in the ADD. The pairs of meta variables must be guaranteed to have
     * the same number of underlying ADD variables.
     *
     * @param metaVariablePairs A vector of meta variable pairs that are to be swapped for one another.
     * @return The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> swapVariables(
        std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const;

    /*!
     * Permutes the given pairs of meta variables in the ADD. The pairs of meta variables must be guaranteed to have
     * the same number of underlying ADD variables. The first component of the i-th entry is substituted by the second component.
     *
     * @param metaVariablePairs A vector of meta variable pairs that are to be permuted.
     * @return The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> permuteVariables(
        std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const;

    /*!
     * Multiplies the current ADD (representing a matrix) with the given matrix by summing over the given meta
     * variables.
     *
     * @param otherMatrix The matrix with which to multiply.
     * @param summationMetaVariables The names of the meta variables over which to sum during the matrix-matrix multiplication.
     * @return An ADD representing the result of the matrix-matrix multiplication.
     */
    AddImpl<LibraryType, ValueType> multiplyMatrix(AddImpl<LibraryType, ValueType> const& otherMatrix,
                                                   std::set<storm::expressions::Variable> const& summationMetaVariables) const;

    /*!
     * Multiplies the current ADD (representing a matrix) with the given matrix (given by a BDD) by summing over
     * the given meta variables.
     *
     * @param otherMatrix The matrix with which to multiply.
     * @param summationMetaVariables The names of the meta variables over which to sum during the matrix-matrix multiplication.
     * @return An ADD representing the result of the matrix-matrix multiplication.
     */
    AddImpl<LibraryType, ValueType> multiplyMatrix(BddImpl<LibraryType> const& otherMatrix,
                                                   std::set<storm::expressions::Variable> const& summationMetaVariables) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value strictly
     * larger than the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    BddImpl<LibraryType> greater(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value larger or equal
     * to the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    BddImpl<LibraryType> greaterOrEqual(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value strictly
     * lower than the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    BddImpl<LibraryType> less(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value less or equal
     * to the given value are mapped to one and all others to zero.
     *
     * @param value The value used for the comparison.
     * @return The resulting BDD.
     */
    BddImpl<LibraryType> lessOrEqual(ValueType const& value) const;

    /*!
     * Computes a BDD that represents the function in which all assignments with a function value unequal to
     * zero are mapped to one and all others to zero.
     *
     * @return The resulting DD.
     */
    BddImpl<LibraryType> notZero() const;

    /*!
     * Computes the constraint of the current ADD with the given constraint. That is, the function value of the
     * resulting ADD will be the same as the current ones for all assignments mapping to one in the constraint
     * and may be different otherwise.
     *
     * @param constraint The constraint to use for the operation.
     * @return The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> constrain(AddImpl<LibraryType, ValueType> const& constraint) const;

    /*!
     * Computes the restriction of the current ADD with the given constraint. That is, the function value of the
     * resulting DD will be the same as the current ones for all assignments mapping to one in the constraint
     * and may be different otherwise.
     *
     * @param constraint The constraint to use for the operation.
     * @return The resulting ADD.
     */
    AddImpl<LibraryType, ValueType> restrict(AddImpl<LibraryType, ValueType> const& constraint) const;

    /*!
     * Retrieves the support of the current ADD.
     *
     * @return The support represented as a BDD.
     */
    BddImpl<LibraryType> getSupport() const override;

    /*!
     * Retrieves the number of encodings that are mapped to a non-zero value.
     *
     * @return The number of encodings that are mapped to a non-zero value.
     */
    virtual uint_fast64_t getNonZeroCount() const override;

    /*!
     * Retrieves the number of leaves of the ADD.
     *
     * @return The number of leaves of the ADD.
     */
    virtual uint_fast64_t getLeafCount() const override;

    /*!
     * Retrieves the number of nodes necessary to represent the DD.
     *
     * @return The number of nodes in this DD.
     */
    virtual uint_fast64_t getNodeCount() const override;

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

    virtual uint_fast64_t getIndex() const override;

    virtual uint_fast64_t getLevel() const override;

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
    std::vector<ValueType> toVector(storm::dd::AddImpl<LibraryType, ValueType> const& matrix, std::vector<uint_fast64_t> const& rowGroupIndices,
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
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<ValueType>> toMatrixVector(storm::dd::AddImpl<LibraryType, ValueType> const& vector,
                                                                                              std::set<storm::expressions::Variable> const& groupMetaVariables,
                                                                                              storm::dd::Odd const& rowOdd,
                                                                                              storm::dd::Odd const& columnOdd) const;
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<ValueType>> toMatrixVector(
        std::vector<uint_fast64_t>&& rowGroupSizes, storm::dd::AddImpl<LibraryType, ValueType> const& vector,
        std::set<storm::expressions::Variable> const& rowMetaVariables, std::set<storm::expressions::Variable> const& columnMetaVariables,
        std::set<storm::expressions::Variable> const& groupMetaVariables, storm::dd::Odd const& rowOdd, storm::dd::Odd const& columnOdd) const;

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
        std::vector<storm::dd::AddImpl<LibraryType, ValueType>> const& vectors, std::set<storm::expressions::Variable> const& groupMetaVariables,
        storm::dd::Odd const& rowOdd, storm::dd::Odd const& columnOdd) const;
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<std::vector<ValueType>>> toMatrixVectors(
        std::vector<uint_fast64_t>&& rowGroupSizes, std::vector<storm::dd::AddImpl<LibraryType, ValueType>> const& vectors,
        std::set<storm::expressions::Variable> const& rowMetaVariables, std::set<storm::expressions::Variable> const& columnMetaVariables,
        std::set<storm::expressions::Variable> const& groupMetaVariables, storm::dd::Odd const& rowOdd, storm::dd::Odd const& columnOdd) const;

    /*!
     * Exports the DD to the given file in the dot format.
     *
     * @param filename The name of the file to which the DD is to be exported.
     */
    void exportToDot(std::string const& filename, bool showVariablesIfPossible = true) const override;

    virtual void exportToText(std::string const& filename) const override;

    /*!
     * Retrieves an iterator that points to the first meta variable assignment with a non-zero function value.
     *
     * @param enumerateDontCareMetaVariables If set to true, all meta variable assignments are enumerated, even
     * if a meta variable does not at all influence the function value.
     * @return An iterator that points to the first meta variable assignment with a non-zero function value.
     */
    AddIteratorImpl<LibraryType, ValueType> begin(bool enumerateDontCareMetaVariables = true) const;

    /*!
     * Retrieves an iterator that points past the end of the container.
     *
     * @return An iterator that points past the end of the container.
     */
    AddIteratorImpl<LibraryType, ValueType> end() const;

    template<DdType LibraryTypePrime, typename ValueTypePrime>
    friend std::ostream& operator<<(std::ostream& out, AddImpl<LibraryTypePrime, ValueTypePrime> const& add);

    /*!
     * Converts the ADD to a BDD by mapping all values unequal to zero to 1. This effectively does the same as
     * a call to notZero().
     *
     * @return The corresponding BDD.
     */
    BddImpl<LibraryType> toBdd() const;

    /*!
     * Creates an ODD based on the current ADD.
     *
     * @return The corresponding ODD.
     */
    Odd createOdd() const;

    /*!
     * Retrieves the internal ADD.
     */
    InternalAdd<LibraryType, ValueType> const& getInternalAdd() const;

    /*!
     * Retrieves the internal ADD.
     */
    InternalDdManager<LibraryType> const& getInternalDdManager() const;

   private:
    /*!
     * Creates an ADD from the given internal ADD.
     *
     * @param ddManager The manager responsible for this DD.
     * @param internalAdd The internal ADD to store.
     * @param containedMetaVariables The meta variables that appear in the DD.
     */
    AddImpl(DdManagerImpl<LibraryType> const& ddManager, InternalAdd<LibraryType, ValueType> const& internalAdd,
            std::set<storm::expressions::Variable> const& containedMetaVariables = std::set<storm::expressions::Variable>());

    /*!
     * We provide a conversion operator from the BDD to its internal type to ease calling the internal functions.
     */
    operator InternalAdd<LibraryType, ValueType>() const;

    /*!
     * Converts the ADD to a row-grouped (sparse) double matrix and the given vector to an equally row-grouped
     * explicit vector. The given offset-labeled DDs are used to determine the correct row and column,
     * respectively, for each entry. Note: this function assumes that the meta variables used to distinguish
     * different row groups are at the very top of the ADD.
     *
     * @param vector The vector that is to be transformed to an equally grouped explicit vector.
     * @param rowMetaVariables The meta variables that encode the rows of the matrix.
     * @param columnMetaVariables The meta variables that encode the columns of the matrix.
     * @param groupMetaVariables The meta variables that are used to distinguish different row groups.
     * @param rowOdd The ODD used for determining the correct row.
     * @param columnOdd The ODD used for determining the correct column.
     * @return The matrix that is represented by this ADD and a vector corresponding to the symbolic vector
     * (if it was given).
     */
    std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<ValueType>> toMatrixVector(storm::dd::AddImpl<LibraryType, ValueType> const& vector,
                                                                                              std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                                                              std::set<storm::expressions::Variable> const& columnMetaVariables,
                                                                                              std::set<storm::expressions::Variable> const& groupMetaVariables,
                                                                                              storm::dd::Odd const& rowOdd,
                                                                                              storm::dd::Odd const& columnOdd) const;

    // The internal ADD that depends on the chosen library.
    InternalAdd<LibraryType, ValueType> internalAdd;
};
}  // namespace dd
}  // namespace storm
