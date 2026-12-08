#include "storm/dd/Add.h"

#include "storm/dd/DdManager.h"
#include "storm/dd/ImplForwarding.h"
#include "storm/dd/Odd.h"
#include "storm/dd/impl/BddImpl.h"
#include "storm/dd/impl/DdManagerImpl.h"

namespace storm {
namespace dd {

template<typename ValueType>
DdManager& Add<ValueType>::getDdManager() const {
    return const_cast<DdManager&>(*manager_);
}

template<typename ValueType>
DdType Add<ValueType>::getDdType() const {
    return std::visit([]<typename Alt>(Alt const&) { return detail::altDdType<Alt>; }, impl_);
}

template<typename ValueType>
bool Add<ValueType>::containsMetaVariable(storm::expressions::Variable const& metaVariable) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(containsMetaVariable), metaVariable);
}

template<typename ValueType>
bool Add<ValueType>::containsMetaVariables(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(containsMetaVariables), metaVariables);
}

template<typename ValueType>
std::set<storm::expressions::Variable> const& Add<ValueType>::getContainedMetaVariables() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getContainedMetaVariables));
}

template<typename ValueType>
std::set<storm::expressions::Variable>& Add<ValueType>::getContainedMetaVariables() {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getContainedMetaVariables));
}

template<typename ValueType>
void Add<ValueType>::addMetaVariables(std::set<storm::expressions::Variable> const& metaVariables) {
    detail::call(impl_, STORM_DD_CALL(addMetaVariables), metaVariables);
}

template<typename ValueType>
void Add<ValueType>::addMetaVariable(storm::expressions::Variable const& metaVariable) {
    detail::call(impl_, STORM_DD_CALL(addMetaVariable), metaVariable);
}

template<typename ValueType>
void Add<ValueType>::removeMetaVariable(storm::expressions::Variable const& metaVariable) {
    detail::call(impl_, STORM_DD_CALL(removeMetaVariable), metaVariable);
}

template<typename ValueType>
void Add<ValueType>::removeMetaVariables(std::set<storm::expressions::Variable> const& metaVariables) {
    detail::call(impl_, STORM_DD_CALL(removeMetaVariables), metaVariables);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::fromVector(DdManager const& ddManager, std::vector<ValueType> const& values, Odd const& odd,
                                          std::set<storm::expressions::Variable> const& metaVariables) {
    return std::visit(
        [&]<DdType T>(std::unique_ptr<storm::dd::DdManagerImpl<T>> const& ptr_) -> Add<ValueType> {
            if constexpr (BackendTraits<T>::template supportsValueType<ValueType>) {
                return detail::lift(
                    storm::dd::AddImpl<T, ValueType>::fromVector(*ptr_, detail::unwrap<T>(values), detail::unwrap<T>(odd), detail::unwrap<T>(metaVariables)),
                    &ddManager);
            } else {
                STORM_LOG_THROW_UNCONDITIONALLY(storm::exceptions::NotSupportedException, "The selected DD library does not support the requested value type.");
            }
        },
        detail::Access::impl(ddManager));
}

template<typename ValueType>
bool Add<ValueType>::operator==(Add<ValueType> const& other) const {
    return std::visit(
        [&]<DdType T>(storm::dd::AddImpl<T, ValueType> const& self_) -> bool {
            if constexpr (BackendTraits<T>::template supportsValueType<ValueType>) {
                return detail::lift(self_.operator==(detail::unwrap<T>(other)), manager_);
            } else {
                STORM_LOG_THROW_UNCONDITIONALLY(storm::exceptions::NotSupportedException, "The selected DD library does not support the requested value type.");
            }
        },
        impl_);
}

template<typename ValueType>
bool Add<ValueType>::operator!=(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator!=), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::operator+(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator+), other);
}

template<typename ValueType>
Add<ValueType>& Add<ValueType>::operator+=(Add<ValueType> const& other) {
    detail::call(impl_, STORM_DD_CALL(operator+=), other);
    return *this;
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::operator*(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator*), other);
}

template<typename ValueType>
Add<ValueType>& Add<ValueType>::operator*=(Add<ValueType> const& other) {
    detail::call(impl_, STORM_DD_CALL(operator*=), other);
    return *this;
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::operator-(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator-), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::operator-() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator-));
}

template<typename ValueType>
Add<ValueType>& Add<ValueType>::operator-=(Add<ValueType> const& other) {
    detail::call(impl_, STORM_DD_CALL(operator-=), other);
    return *this;
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::operator/(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator/), other);
}

template<typename ValueType>
Add<ValueType>& Add<ValueType>::operator/=(Add<ValueType> const& other) {
    detail::call(impl_, STORM_DD_CALL(operator/=), other);
    return *this;
}

template<typename ValueType>
Bdd Add<ValueType>::equals(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(equals), other);
}

template<typename ValueType>
Bdd Add<ValueType>::notEquals(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(notEquals), other);
}

template<typename ValueType>
Bdd Add<ValueType>::less(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(less), other);
}

template<typename ValueType>
Bdd Add<ValueType>::lessOrEqual(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(lessOrEqual), other);
}

template<typename ValueType>
Bdd Add<ValueType>::greater(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(greater), other);
}

template<typename ValueType>
Bdd Add<ValueType>::greaterOrEqual(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(greaterOrEqual), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::pow(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(pow), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::mod(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(mod), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::logxy(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(logxy), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::floor() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(floor));
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::ceil() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(ceil));
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::minimum(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(minimum), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::maximum(Add<ValueType> const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(maximum), other);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::sumAbstract(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(sumAbstract), metaVariables);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::minAbstract(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(minAbstract), metaVariables);
}

template<typename ValueType>
Bdd Add<ValueType>::minAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(minAbstractRepresentative), metaVariables);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::maxAbstract(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(maxAbstract), metaVariables);
}

template<typename ValueType>
Bdd Add<ValueType>::maxAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(maxAbstractRepresentative), metaVariables);
}

template<typename ValueType>
bool Add<ValueType>::equalModuloPrecision(Add<ValueType> const& other, ValueType const& precision, bool relative) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(equalModuloPrecision), other, precision, relative);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::renameVariables(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(renameVariables), from, to);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::renameVariablesAbstract(std::set<storm::expressions::Variable> const& from,
                                                       std::set<storm::expressions::Variable> const& to) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(renameVariablesAbstract), from, to);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::swapVariables(
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(swapVariables), metaVariablePairs);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::permuteVariables(
    std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(permuteVariables), metaVariablePairs);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::multiplyMatrix(Add<ValueType> const& otherMatrix, std::set<storm::expressions::Variable> const& summationMetaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(multiplyMatrix), otherMatrix, summationMetaVariables);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::multiplyMatrix(Bdd const& otherMatrix, std::set<storm::expressions::Variable> const& summationMetaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(multiplyMatrix), otherMatrix, summationMetaVariables);
}

template<typename ValueType>
Bdd Add<ValueType>::greater(ValueType const& value) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(greater), value);
}

template<typename ValueType>
Bdd Add<ValueType>::greaterOrEqual(ValueType const& value) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(greaterOrEqual), value);
}

template<typename ValueType>
Bdd Add<ValueType>::less(ValueType const& value) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(less), value);
}

template<typename ValueType>
Bdd Add<ValueType>::lessOrEqual(ValueType const& value) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(lessOrEqual), value);
}

template<typename ValueType>
Bdd Add<ValueType>::notZero() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(notZero));
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::constrain(Add<ValueType> const& constraint) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(constrain), constraint);
}

template<typename ValueType>
Add<ValueType> Add<ValueType>::restrict(Add<ValueType> const& constraint) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(restrict), constraint);
}

template<typename ValueType>
Bdd Add<ValueType>::getSupport() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getSupport));
}

template<typename ValueType>
uint_fast64_t Add<ValueType>::getNonZeroCount() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getNonZeroCount));
}

template<typename ValueType>
uint_fast64_t Add<ValueType>::getLeafCount() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getLeafCount));
}

template<typename ValueType>
uint_fast64_t Add<ValueType>::getNodeCount() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getNodeCount));
}

template<typename ValueType>
ValueType Add<ValueType>::getMin() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getMin));
}

template<typename ValueType>
ValueType Add<ValueType>::getMax() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getMax));
}

template<typename ValueType>
void Add<ValueType>::setValue(storm::expressions::Variable const& metaVariable, int_fast64_t variableValue, ValueType const& targetValue) {
    detail::call(impl_, STORM_DD_CALL(setValue), metaVariable, variableValue, targetValue);
}

template<typename ValueType>
void Add<ValueType>::setValue(storm::expressions::Variable const& metaVariable1, int_fast64_t variableValue1, storm::expressions::Variable const& metaVariable2,
                              int_fast64_t variableValue2, ValueType const& targetValue) {
    detail::call(impl_, STORM_DD_CALL(setValue), metaVariable1, variableValue1, metaVariable2, variableValue2, targetValue);
}

template<typename ValueType>
void Add<ValueType>::setValue(std::map<storm::expressions::Variable, int_fast64_t> const& metaVariableToValueMap, ValueType const& targetValue) {
    detail::call(impl_, STORM_DD_CALL(setValue), metaVariableToValueMap, targetValue);
}

template<typename ValueType>
ValueType Add<ValueType>::getValue(std::map<storm::expressions::Variable, int_fast64_t> const& metaVariableToValueMap) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getValue), metaVariableToValueMap);
}

template<typename ValueType>
bool Add<ValueType>::isOne() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(isOne));
}

template<typename ValueType>
bool Add<ValueType>::isZero() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(isZero));
}

template<typename ValueType>
bool Add<ValueType>::isConstant() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(isConstant));
}

template<typename ValueType>
uint_fast64_t Add<ValueType>::getIndex() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getIndex));
}

template<typename ValueType>
uint_fast64_t Add<ValueType>::getLevel() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getLevel));
}

template<typename ValueType>
std::vector<ValueType> Add<ValueType>::toVector() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toVector));
}

template<typename ValueType>
std::vector<ValueType> Add<ValueType>::toVector(Odd const& rowOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toVector), rowOdd);
}

template<typename ValueType>
std::vector<ValueType> Add<ValueType>::toVector(Add<ValueType> const& matrix, std::vector<uint_fast64_t> const& rowGroupIndices,
                                                std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                std::set<storm::expressions::Variable> const& columnMetaVariables,
                                                std::set<storm::expressions::Variable> const& groupMetaVariables, Odd const& rowOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toVector), matrix, rowGroupIndices, rowMetaVariables, columnMetaVariables, groupMetaVariables,
                           rowOdd);
}

template<typename ValueType>
storm::storage::SparseMatrix<ValueType> Add<ValueType>::toMatrix() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrix));
}

template<typename ValueType>
storm::storage::SparseMatrix<ValueType> Add<ValueType>::toMatrix(Odd const& rowOdd, Odd const& columnOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrix), rowOdd, columnOdd);
}

template<typename ValueType>
storm::storage::SparseMatrix<ValueType> Add<ValueType>::toMatrix(std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                                 std::set<storm::expressions::Variable> const& columnMetaVariables, Odd const& rowOdd,
                                                                 Odd const& columnOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrix), rowMetaVariables, columnMetaVariables, rowOdd, columnOdd);
}

template<typename ValueType>
storm::storage::SparseMatrix<ValueType> Add<ValueType>::toMatrix(std::set<storm::expressions::Variable> const& groupMetaVariables, Odd const& rowOdd,
                                                                 Odd const& columnOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrix), groupMetaVariables, rowOdd, columnOdd);
}

template<typename ValueType>
std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<ValueType>> Add<ValueType>::toMatrixVector(
    Add<ValueType> const& vector, std::set<storm::expressions::Variable> const& groupMetaVariables, Odd const& rowOdd, Odd const& columnOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrixVector), vector, groupMetaVariables, rowOdd, columnOdd);
}

template<typename ValueType>
std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<ValueType>> Add<ValueType>::toMatrixVector(
    std::vector<uint_fast64_t>&& rowGroupSizes, Add<ValueType> const& vector, std::set<storm::expressions::Variable> const& rowMetaVariables,
    std::set<storm::expressions::Variable> const& columnMetaVariables, std::set<storm::expressions::Variable> const& groupMetaVariables, Odd const& rowOdd,
    Odd const& columnOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrixVector), std::move(rowGroupSizes), vector, rowMetaVariables, columnMetaVariables,
                           groupMetaVariables, rowOdd, columnOdd);
}

template<typename ValueType>
std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<std::vector<ValueType>>> Add<ValueType>::toMatrixVectors(
    std::vector<Add<ValueType>> const& vectors, std::set<storm::expressions::Variable> const& groupMetaVariables, Odd const& rowOdd,
    Odd const& columnOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrixVectors), vectors, groupMetaVariables, rowOdd, columnOdd);
}

template<typename ValueType>
std::pair<storm::storage::SparseMatrix<ValueType>, std::vector<std::vector<ValueType>>> Add<ValueType>::toMatrixVectors(
    std::vector<uint_fast64_t>&& rowGroupSizes, std::vector<Add<ValueType>> const& vectors, std::set<storm::expressions::Variable> const& rowMetaVariables,
    std::set<storm::expressions::Variable> const& columnMetaVariables, std::set<storm::expressions::Variable> const& groupMetaVariables, Odd const& rowOdd,
    Odd const& columnOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toMatrixVectors), std::move(rowGroupSizes), vectors, rowMetaVariables, columnMetaVariables,
                           groupMetaVariables, rowOdd, columnOdd);
}

template<typename ValueType>
void Add<ValueType>::exportToDot(std::string const& filename, bool showVariablesIfPossible) const {
    detail::call(impl_, STORM_DD_CALL(exportToDot), filename, showVariablesIfPossible);
}

template<typename ValueType>
void Add<ValueType>::exportToText(std::string const& filename) const {
    detail::call(impl_, STORM_DD_CALL(exportToText), filename);
}

template<typename ValueType>
Bdd Add<ValueType>::toBdd() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toBdd));
}

template<typename ValueType>
Odd Add<ValueType>::createOdd() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(createOdd));
}

template<typename ValueType>
typename Add<ValueType>::MatrixAndLabeling Add<ValueType>::toLabeledMatrix(
    std::set<storm::expressions::Variable> const& rowMetaVariables, std::set<storm::expressions::Variable> const& columnMetaVariables,
    std::set<storm::expressions::Variable> const& groupMetaVariables, Odd const& rowOdd, Odd const& columnOdd,
    std::vector<std::set<storm::expressions::Variable>> const& labelMetaVariables) const {
    return std::visit(
        [&]<DdType T>(storm::dd::AddImpl<T, ValueType> const& self_) -> MatrixAndLabeling {
            auto impl =
                self_.toLabeledMatrix(detail::unwrap<T>(rowMetaVariables), detail::unwrap<T>(columnMetaVariables), detail::unwrap<T>(groupMetaVariables),
                                      detail::unwrap<T>(rowOdd), detail::unwrap<T>(columnOdd), detail::unwrap<T>(labelMetaVariables));
            MatrixAndLabeling result(std::move(impl.matrix));
            result.labelings = std::move(impl.labelings);
            return result;
        },
        impl_);
}

template<typename ValueType>
template<typename TargetValueType>
Add<TargetValueType> Add<ValueType>::toValueType() const {
    return std::visit(
        [&]<DdType T>(storm::dd::AddImpl<T, ValueType> const& self_) -> Add<TargetValueType> {
            if constexpr (std::is_same_v<TargetValueType, ValueType>) {
                return *this;
            } else if constexpr (BackendTraits<T>::template supportsValueType<TargetValueType>) {
                return Add<TargetValueType>(self_.template toValueType<TargetValueType>(), manager_);
            } else {
                STORM_LOG_THROW_UNCONDITIONALLY(storm::exceptions::NotSupportedException, "The selected DD library does not support the requested value type.");
            }
        },
        impl_);
}

template<typename ValueType>
Add<storm::RationalNumber> Add<ValueType>::sharpenKwekMehlhorn(uint64_t precision) const {
    return std::visit(
        [&]<DdType T>(storm::dd::AddImpl<T, ValueType> const& self_) -> Add<storm::RationalNumber> {
            if constexpr (SupportsSharpening<T, ValueType>) {
                return Add<storm::RationalNumber>(self_.sharpenKwekMehlhorn(precision), manager_);
            } else {
                STORM_LOG_THROW_UNCONDITIONALLY(storm::exceptions::NotSupportedException, "Operation not supported.");
            }
        },
        impl_);
}

template<typename ValueType>
AddIterator<ValueType> Add<ValueType>::begin(bool enumerateDontCareMetaVariables) const {
    return std::visit(
        [&]<DdType T>(storm::dd::AddImpl<T, ValueType> const& self_) -> AddIterator<ValueType> {
            return AddIterator<ValueType>(self_.begin(enumerateDontCareMetaVariables));
        },
        impl_);
}

template<typename ValueType>
AddIterator<ValueType> Add<ValueType>::end() const {
    return std::visit([&]<DdType T>(storm::dd::AddImpl<T, ValueType> const& self_) -> AddIterator<ValueType> { return AddIterator<ValueType>(self_.end()); },
                      impl_);
}

template<typename ValueType>
std::ostream& operator<<(std::ostream& out, Add<ValueType> const& add) {
    std::visit([&]<DdType T>(storm::dd::AddImpl<T, ValueType> const& self_) { out << self_; }, add.impl_);
    return out;
}

template class Add<double>;
template class Add<uint_fast64_t>;
template class Add<storm::RationalNumber>;
template class Add<storm::RationalFunction>;

template Add<double> Add<storm::RationalNumber>::toValueType<double>() const;
template Add<double> Add<storm::RationalFunction>::toValueType<double>() const;
template Add<double> Add<double>::toValueType<double>() const;
template Add<uint_fast64_t> Add<uint_fast64_t>::toValueType<uint_fast64_t>() const;
template Add<storm::RationalNumber> Add<double>::toValueType<storm::RationalNumber>() const;
template Add<storm::RationalNumber> Add<storm::RationalNumber>::toValueType<storm::RationalNumber>() const;
template Add<storm::RationalFunction> Add<storm::RationalFunction>::toValueType<storm::RationalFunction>() const;

template std::ostream& operator<<(std::ostream& out, Add<double> const& add);
template std::ostream& operator<<(std::ostream& out, Add<uint_fast64_t> const& add);
template std::ostream& operator<<(std::ostream& out, Add<storm::RationalNumber> const& add);
template std::ostream& operator<<(std::ostream& out, Add<storm::RationalFunction> const& add);

}  // namespace dd
}  // namespace storm
