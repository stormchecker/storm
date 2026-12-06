#include "storm/dd/Bdd.h"

#include "storm/dd/Add.h"
#include "storm/dd/DdManager.h"
#include "storm/dd/ImplForwarding.h"
#include "storm/dd/Odd.h"
#include "storm/dd/impl/AddImpl.h"
#include "storm/dd/impl/DdManagerImpl.h"
#include "storm/logic/ComparisonType.h"

namespace storm {
namespace dd {

DdManager& Bdd::getDdManager() const {
    return const_cast<DdManager&>(*manager_);
}

DdType Bdd::getDdType() const {
    return std::visit([]<typename Alt>(Alt const&) { return detail::altDdType<Alt>; }, impl_);
}

bool Bdd::containsMetaVariable(storm::expressions::Variable const& metaVariable) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(containsMetaVariable), metaVariable);
}

bool Bdd::containsMetaVariables(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(containsMetaVariables), metaVariables);
}

std::set<storm::expressions::Variable> const& Bdd::getContainedMetaVariables() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getContainedMetaVariables));
}

std::set<storm::expressions::Variable>& Bdd::getContainedMetaVariables() {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getContainedMetaVariables));
}

void Bdd::addMetaVariables(std::set<storm::expressions::Variable> const& metaVariables) {
    detail::call(impl_, STORM_DD_CALL(addMetaVariables), metaVariables);
}

void Bdd::addMetaVariable(storm::expressions::Variable const& metaVariable) {
    detail::call(impl_, STORM_DD_CALL(addMetaVariable), metaVariable);
}

void Bdd::removeMetaVariable(storm::expressions::Variable const& metaVariable) {
    detail::call(impl_, STORM_DD_CALL(removeMetaVariable), metaVariable);
}

void Bdd::removeMetaVariables(std::set<storm::expressions::Variable> const& metaVariables) {
    detail::call(impl_, STORM_DD_CALL(removeMetaVariables), metaVariables);
}

Bdd Bdd::getEncoding(DdManager const& ddManager, uint64_t targetOffset, Odd const& odd, std::set<storm::expressions::Variable> const& metaVariables) {
    return std::visit(
        [&]<DdType T>(std::unique_ptr<storm::dd::DdManagerImpl<T>> const& ptr_) -> Bdd {
            return detail::lift(
                storm::dd::BddImpl<T>::getEncoding(*ptr_, detail::unwrap<T>(targetOffset), detail::unwrap<T>(odd), detail::unwrap<T>(metaVariables)),
                &ddManager);
        },
        detail::Access::impl(ddManager));
}

Bdd Bdd::fromVector(DdManager const& ddManager, storm::storage::BitVector const& truthValues, Odd const& odd,
                    std::set<storm::expressions::Variable> const& metaVariables) {
    return std::visit(
        [&]<DdType T>(std::unique_ptr<storm::dd::DdManagerImpl<T>> const& ptr_) -> Bdd {
            return detail::lift(
                storm::dd::BddImpl<T>::fromVector(*ptr_, detail::unwrap<T>(truthValues), detail::unwrap<T>(odd), detail::unwrap<T>(metaVariables)), &ddManager);
        },
        detail::Access::impl(ddManager));
}

template<typename ValueType>
Bdd Bdd::fromVector(DdManager const& ddManager, std::vector<ValueType> const& explicitValues, Odd const& odd,
                    std::set<storm::expressions::Variable> const& metaVariables, storm::logic::ComparisonType comparisonType, ValueType value) {
    return std::visit(
        [&]<DdType T>(std::unique_ptr<storm::dd::DdManagerImpl<T>> const& ptr_) -> Bdd {
            if constexpr (BackendTraits<T>::template supportsValueType<ValueType>) {
                return detail::lift(storm::dd::BddImpl<T>::template fromVector<ValueType>(*ptr_, detail::unwrap<T>(explicitValues), detail::unwrap<T>(odd),
                                                                                          detail::unwrap<T>(metaVariables), detail::unwrap<T>(comparisonType),
                                                                                          detail::unwrap<T>(value)),
                                    &ddManager);
            } else {
                STORM_LOG_THROW_UNCONDITIONALLY(storm::exceptions::NotSupportedException, "The selected DD library does not support the requested value type.");
            }
        },
        detail::Access::impl(ddManager));
}

bool Bdd::operator==(Bdd const& other) const {
    return std::visit([&]<DdType T>(storm::dd::BddImpl<T> const& self_) -> bool { return detail::lift(self_.operator==(detail::unwrap<T>(other)), manager_); },
                      impl_);
}

bool Bdd::operator!=(Bdd const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator!=), other);
}

Bdd Bdd::ite(Bdd const& thenBdd, Bdd const& elseBdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(ite), thenBdd, elseBdd);
}

template<typename ValueType>
Add<ValueType> Bdd::ite(Add<ValueType> const& thenAdd, Add<ValueType> const& elseAdd) const {
    return detail::forwardSupporting<Add<ValueType>, ValueType>(manager_, impl_, STORM_DD_CALL_T(ite, ValueType), thenAdd, elseAdd);
}

Bdd Bdd::operator||(Bdd const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator||), other);
}

Bdd& Bdd::operator|=(Bdd const& other) {
    detail::call(impl_, STORM_DD_CALL(operator|=), other);
    return *this;
}

Bdd Bdd::operator&&(Bdd const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator&&), other);
}

Bdd& Bdd::operator&=(Bdd const& other) {
    detail::call(impl_, STORM_DD_CALL(operator&=), other);
    return *this;
}

Bdd Bdd::iff(Bdd const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(iff), other);
}

Bdd Bdd::exclusiveOr(Bdd const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(exclusiveOr), other);
}

Bdd Bdd::implies(Bdd const& other) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(implies), other);
}

Bdd Bdd::operator!() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(operator!));
}

Bdd& Bdd::complement() {
    detail::call(impl_, STORM_DD_CALL(complement));
    return *this;
}

Bdd Bdd::existsAbstract(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(existsAbstract), metaVariables);
}

Bdd Bdd::existsAbstractRepresentative(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(existsAbstractRepresentative), metaVariables);
}

Bdd Bdd::universalAbstract(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(universalAbstract), metaVariables);
}

Bdd Bdd::andExists(Bdd const& other, std::set<storm::expressions::Variable> const& existentialVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(andExists), other, existentialVariables);
}

Bdd Bdd::constrain(Bdd const& constraint) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(constrain), constraint);
}

Bdd Bdd::restrict(Bdd const& constraint) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(restrict), constraint);
}

Bdd Bdd::relationalProduct(Bdd const& relation, std::set<storm::expressions::Variable> const& rowMetaVariables,
                           std::set<storm::expressions::Variable> const& columnMetaVariables) const {
    return std::visit(
        [&]<DdType T>(storm::dd::BddImpl<T> const& self_) -> Bdd {
            return detail::lift(
                self_.relationalProduct(detail::unwrap<T>(relation), detail::unwrap<T>(rowMetaVariables), detail::unwrap<T>(columnMetaVariables)), manager_);
        },
        impl_);
}

Bdd Bdd::inverseRelationalProduct(Bdd const& relation, std::set<storm::expressions::Variable> const& rowMetaVariables,
                                  std::set<storm::expressions::Variable> const& columnMetaVariables) const {
    return std::visit(
        [&]<DdType T>(storm::dd::BddImpl<T> const& self_) -> Bdd {
            return detail::lift(
                self_.inverseRelationalProduct(detail::unwrap<T>(relation), detail::unwrap<T>(rowMetaVariables), detail::unwrap<T>(columnMetaVariables)),
                manager_);
        },
        impl_);
}

Bdd Bdd::inverseRelationalProductWithExtendedRelation(Bdd const& relation, std::set<storm::expressions::Variable> const& rowMetaVariables,
                                                      std::set<storm::expressions::Variable> const& columnMetaVariables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(inverseRelationalProductWithExtendedRelation), relation, rowMetaVariables, columnMetaVariables);
}

Bdd Bdd::swapVariables(std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& metaVariablePairs) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(swapVariables), metaVariablePairs);
}

Bdd Bdd::renameVariables(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(renameVariables), from, to);
}

Bdd Bdd::renameVariablesAbstract(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(renameVariablesAbstract), from, to);
}

Bdd Bdd::renameVariablesConcretize(std::set<storm::expressions::Variable> const& from, std::set<storm::expressions::Variable> const& to) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(renameVariablesConcretize), from, to);
}

bool Bdd::isOne() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(isOne));
}

bool Bdd::isZero() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(isZero));
}

template<typename ValueType>
Add<ValueType> Bdd::toAdd() const {
    return detail::forwardSupporting<Add<ValueType>, ValueType>(manager_, impl_, STORM_DD_CALL_T(toAdd, ValueType));
}

std::vector<Bdd> Bdd::split(std::set<storm::expressions::Variable> const& variables) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(split), variables);
}

storm::storage::BitVector Bdd::toVector(Odd const& rowOdd) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toVector), rowOdd);
}

std::pair<std::vector<storm::expressions::Expression>, std::unordered_map<uint_fast64_t, storm::expressions::Variable>> Bdd::toExpression(
    storm::expressions::ExpressionManager& manager) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(toExpression), manager);
}

Bdd Bdd::getSupport() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getSupport));
}

uint_fast64_t Bdd::getNonZeroCount() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getNonZeroCount));
}

uint_fast64_t Bdd::getLeafCount() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getLeafCount));
}

uint_fast64_t Bdd::getNodeCount() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getNodeCount));
}

uint_fast64_t Bdd::getIndex() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getIndex));
}

uint_fast64_t Bdd::getLevel() const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(getLevel));
}

void Bdd::exportToDot(std::string const& filename, bool showVariablesIfPossible) const {
    detail::call(impl_, STORM_DD_CALL(exportToDot), filename, showVariablesIfPossible);
}

void Bdd::exportToText(std::string const& filename) const {
    detail::call(impl_, STORM_DD_CALL(exportToText), filename);
}

Bdd Bdd::getCube(DdManager const& manager, std::set<storm::expressions::Variable> const& metaVariables) {
    return std::visit(
        [&]<DdType T>(std::unique_ptr<storm::dd::DdManagerImpl<T>> const& ptr_) -> Bdd {
            return detail::lift(storm::dd::BddImpl<T>::getCube(*ptr_, detail::unwrap<T>(metaVariables)), &manager);
        },
        detail::Access::impl(manager));
}

Odd Bdd::createOdd() const {
    return std::visit([&]<DdType T>(storm::dd::BddImpl<T> const& self_) -> Odd { return detail::lift(self_.createOdd(), manager_); }, impl_);
}

template<typename ValueType>
std::vector<ValueType> Bdd::filterExplicitVector(Odd const& odd, std::vector<ValueType> const& values) const {
    return detail::forwardSupporting<std::vector<ValueType>, ValueType>(manager_, impl_, STORM_DD_CALL_T(filterExplicitVector, ValueType), odd, values);
}

storm::storage::BitVector Bdd::filterExplicitVector(Odd const& odd, storm::storage::BitVector const& values) const {
    return detail::forward(manager_, impl_, STORM_DD_CALL(filterExplicitVector), odd, values);
}

template Bdd Bdd::fromVector<double>(DdManager const&, std::vector<double> const&, Odd const&, std::set<storm::expressions::Variable> const&,
                                     storm::logic::ComparisonType, double);
template Bdd Bdd::fromVector<storm::RationalNumber>(DdManager const&, std::vector<storm::RationalNumber> const&, Odd const&,
                                                    std::set<storm::expressions::Variable> const&, storm::logic::ComparisonType, storm::RationalNumber);
template Bdd Bdd::fromVector<storm::RationalFunction>(DdManager const&, std::vector<storm::RationalFunction> const&, Odd const&,
                                                      std::set<storm::expressions::Variable> const&, storm::logic::ComparisonType, storm::RationalFunction);
template Add<double> Bdd::ite<double>(Add<double> const&, Add<double> const&) const;
template Add<uint_fast64_t> Bdd::ite<uint_fast64_t>(Add<uint_fast64_t> const&, Add<uint_fast64_t> const&) const;
template Add<storm::RationalNumber> Bdd::ite<storm::RationalNumber>(Add<storm::RationalNumber> const&, Add<storm::RationalNumber> const&) const;
template Add<storm::RationalFunction> Bdd::ite<storm::RationalFunction>(Add<storm::RationalFunction> const&, Add<storm::RationalFunction> const&) const;
template Add<double> Bdd::toAdd<double>() const;
template Add<uint_fast64_t> Bdd::toAdd<uint_fast64_t>() const;
template Add<storm::RationalNumber> Bdd::toAdd<storm::RationalNumber>() const;
template Add<storm::RationalFunction> Bdd::toAdd<storm::RationalFunction>() const;
template std::vector<double> Bdd::filterExplicitVector<double>(Odd const&, std::vector<double> const&) const;
template std::vector<uint_fast64_t> Bdd::filterExplicitVector<uint_fast64_t>(Odd const&, std::vector<uint_fast64_t> const&) const;
template std::vector<storm::RationalNumber> Bdd::filterExplicitVector<storm::RationalNumber>(Odd const&, std::vector<storm::RationalNumber> const&) const;
template std::vector<storm::RationalFunction> Bdd::filterExplicitVector<storm::RationalFunction>(Odd const&, std::vector<storm::RationalFunction> const&) const;

}  // namespace dd
}  // namespace storm
