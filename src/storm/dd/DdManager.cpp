#include "storm/dd/DdManager.h"

#include "storm/dd/ImplForwarding.h"
#include "storm/dd/impl/BddImpl.h"
#include "storm/environment/Environment.h"

namespace storm {
namespace dd {

DdManager::DdManager(DdType type, storm::Environment const& env) {
    dispatchDdType(
        type, [&]<DdType T>() { impl_.template emplace<std::unique_ptr<storm::dd::DdManagerImpl<T>>>(std::make_unique<storm::dd::DdManagerImpl<T>>(env)); });
}

std::shared_ptr<DdManager> DdManager::create(DdType type, storm::Environment const& env) {
    return std::shared_ptr<DdManager>(new DdManager(type, env));
}

std::shared_ptr<DdManager> DdManager::createWithDefaultEnvironment(DdType type) {
    storm::Environment env;
    return create(type, env);
}

std::shared_ptr<DdManager> DdManager::asSharedPointer() {
    return this->shared_from_this();
}

std::shared_ptr<DdManager const> DdManager::asSharedPointer() const {
    return this->shared_from_this();
}

DdType DdManager::getDdType() const {
    return std::visit([]<typename Alt>(Alt const&) { return detail::altDdType<Alt>; }, impl_);
}

DdMetaVariable const& DdManager::getMetaVariable(storm::expressions::Variable const& variable) const {
    auto it = metaVariables_.find(variable);
    if (it == metaVariables_.end()) {
        it = std::visit(
            [&]<DdType T>(std::unique_ptr<storm::dd::DdManagerImpl<T>> const& ptr_) {
                return metaVariables_.emplace(variable, DdMetaVariable(ptr_->getMetaVariable(variable), this)).first;
            },
            impl_);
    }
    return it->second;
}

Bdd DdManager::getBddOne() const {
    return detail::forward(this, impl_, STORM_DD_CALL(getBddOne));
}

template<typename ValueType>
Add<ValueType> DdManager::getAddOne() const {
    return detail::forwardSupporting<Add<ValueType>, ValueType>(this, impl_, STORM_DD_CALL_T(getAddOne, ValueType));
}

Bdd DdManager::getBddZero() const {
    return detail::forward(this, impl_, STORM_DD_CALL(getBddZero));
}

template<typename ValueType>
Add<ValueType> DdManager::getAddZero() const {
    return detail::forwardSupporting<Add<ValueType>, ValueType>(this, impl_, STORM_DD_CALL_T(getAddZero, ValueType));
}

template<typename ValueType>
Add<ValueType> DdManager::getAddUndefined() const {
    return detail::forwardIf<Add<ValueType>, detail::UndefinedSupport<ValueType>>(this, impl_, STORM_DD_CALL_T(getAddUndefined, ValueType));
}

template<typename ValueType>
Add<ValueType> DdManager::getInfinity() const {
    return detail::forwardSupporting<Add<ValueType>, ValueType>(this, impl_, STORM_DD_CALL_T(getInfinity, ValueType));
}

template<typename ValueType>
Add<ValueType> DdManager::getConstant(ValueType const& value) const {
    return detail::forwardSupporting<Add<ValueType>, ValueType>(this, impl_, STORM_DD_CALL_T(getConstant, ValueType), value);
}

Bdd DdManager::getEncoding(storm::expressions::Variable const& variable, int_fast64_t value, bool mostSignificantBitAtTop) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getEncoding), variable, value, mostSignificantBitAtTop);
}

Bdd DdManager::getRange(storm::expressions::Variable const& variable) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getRange), variable);
}

template<typename ValueType>
Add<ValueType> DdManager::getIdentity(storm::expressions::Variable const& variable) const {
    return detail::forwardSupporting<Add<ValueType>, ValueType>(this, impl_, STORM_DD_CALL_T(getIdentity, ValueType), variable);
}

Bdd DdManager::getIdentity(std::vector<std::pair<storm::expressions::Variable, storm::expressions::Variable>> const& variablePairs,
                           bool restrictToFirstRange) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getIdentity), variablePairs, restrictToFirstRange);
}

Bdd DdManager::getIdentity(storm::expressions::Variable const& first, storm::expressions::Variable const& second, bool restrictToFirstRange) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getIdentity), first, second, restrictToFirstRange);
}

Bdd DdManager::getCube(storm::expressions::Variable const& variable) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getCube), variable);
}

Bdd DdManager::getCube(std::set<storm::expressions::Variable> const& variables) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getCube), variables);
}

std::vector<storm::expressions::Variable> DdManager::cloneVariable(storm::expressions::Variable const& variable, std::string const& newVariableName,
                                                                   boost::optional<uint64_t> const& numberOfLayers) {
    return detail::forward(this, impl_, STORM_DD_CALL(cloneVariable), variable, newVariableName, numberOfLayers);
}

std::pair<storm::expressions::Variable, storm::expressions::Variable> DdManager::addMetaVariable(
    std::string const& variableName, int_fast64_t low, int_fast64_t high,
    boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position) {
    return std::visit(
        [&]<DdType T>(std::unique_ptr<storm::dd::DdManagerImpl<T>>& ptr_) -> std::pair<storm::expressions::Variable, storm::expressions::Variable> {
            auto& self_ = *ptr_;
            return detail::lift(
                self_.addMetaVariable(detail::unwrap<T>(variableName), detail::unwrap<T>(low), detail::unwrap<T>(high), detail::unwrap<T>(position)), this);
        },
        impl_);
}

std::vector<storm::expressions::Variable> DdManager::addMetaVariable(
    std::string const& variableName, int_fast64_t low, int_fast64_t high, uint64_t numberOfLayers,
    boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position) {
    return detail::forward(this, impl_, STORM_DD_CALL(addMetaVariable), variableName, low, high, numberOfLayers, position);
}

std::vector<storm::expressions::Variable> DdManager::addBitVectorMetaVariable(
    std::string const& variableName, uint64_t bits, uint64_t numberOfLayers,
    boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position) {
    return detail::forward(this, impl_, STORM_DD_CALL(addBitVectorMetaVariable), variableName, bits, numberOfLayers, position);
}

std::pair<storm::expressions::Variable, storm::expressions::Variable> DdManager::addMetaVariable(
    std::string const& variableName, boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position) {
    return detail::forward(this, impl_, STORM_DD_CALL(addMetaVariable), variableName, position);
}

std::vector<storm::expressions::Variable> DdManager::addMetaVariable(
    std::string const& variableName, uint64_t numberOfLayers, boost::optional<std::pair<MetaVariablePosition, storm::expressions::Variable>> const& position) {
    return detail::forward(this, impl_, STORM_DD_CALL(addMetaVariable), variableName, numberOfLayers, position);
}

std::set<std::string> DdManager::getAllMetaVariableNames() const {
    return detail::forward(this, impl_, STORM_DD_CALL(getAllMetaVariableNames));
}

std::size_t DdManager::getNumberOfMetaVariables() const {
    return detail::forward(this, impl_, STORM_DD_CALL(getNumberOfMetaVariables));
}

bool DdManager::hasMetaVariable(std::string const& variableName) const {
    return detail::forward(this, impl_, STORM_DD_CALL(hasMetaVariable), variableName);
}

storm::expressions::Variable DdManager::getMetaVariable(std::string const& variableName) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getMetaVariable), variableName);
}

bool DdManager::supportsOrderedInsertion() const {
    return detail::forward(this, impl_, STORM_DD_CALL(supportsOrderedInsertion));
}

void DdManager::allowDynamicReordering(bool value) {
    detail::call(impl_, STORM_DD_CALL(allowDynamicReordering), value);
}

bool DdManager::isDynamicReorderingAllowed() const {
    return detail::forward(this, impl_, STORM_DD_CALL(isDynamicReorderingAllowed));
}

void DdManager::triggerReordering() {
    detail::call(impl_, STORM_DD_CALL(triggerReordering));
}

std::set<storm::expressions::Variable> DdManager::getAllMetaVariables() const {
    return detail::forward(this, impl_, STORM_DD_CALL(getAllMetaVariables));
}

std::vector<uint_fast64_t> DdManager::getSortedVariableIndices() const {
    return detail::forward(this, impl_, STORM_DD_CALL(getSortedVariableIndices));
}

std::vector<uint_fast64_t> DdManager::getSortedVariableIndices(std::set<storm::expressions::Variable> const& metaVariables) const {
    return detail::forward(this, impl_, STORM_DD_CALL(getSortedVariableIndices), metaVariables);
}

void DdManager::debugCheck() const {
    detail::call(impl_, STORM_DD_CALL(debugCheck));
}

void DdManager::execute(std::function<void()> const& f) const {
    detail::call(impl_, STORM_DD_CALL(execute), f);
}

template Add<double> DdManager::getAddOne<double>() const;
template Add<uint_fast64_t> DdManager::getAddOne<uint_fast64_t>() const;
template Add<storm::RationalNumber> DdManager::getAddOne<storm::RationalNumber>() const;
template Add<storm::RationalFunction> DdManager::getAddOne<storm::RationalFunction>() const;
template Add<double> DdManager::getAddZero<double>() const;
template Add<uint_fast64_t> DdManager::getAddZero<uint_fast64_t>() const;
template Add<storm::RationalNumber> DdManager::getAddZero<storm::RationalNumber>() const;
template Add<storm::RationalFunction> DdManager::getAddZero<storm::RationalFunction>() const;
template Add<double> DdManager::getAddUndefined<double>() const;
template Add<uint_fast64_t> DdManager::getAddUndefined<uint_fast64_t>() const;
template Add<storm::RationalNumber> DdManager::getAddUndefined<storm::RationalNumber>() const;
template Add<storm::RationalFunction> DdManager::getAddUndefined<storm::RationalFunction>() const;
template Add<double> DdManager::getInfinity<double>() const;
template Add<storm::RationalNumber> DdManager::getInfinity<storm::RationalNumber>() const;
template Add<storm::RationalFunction> DdManager::getInfinity<storm::RationalFunction>() const;
template Add<double> DdManager::getConstant<double>(double const&) const;
template Add<uint_fast64_t> DdManager::getConstant<uint_fast64_t>(uint_fast64_t const&) const;
template Add<storm::RationalNumber> DdManager::getConstant<storm::RationalNumber>(storm::RationalNumber const&) const;
template Add<storm::RationalFunction> DdManager::getConstant<storm::RationalFunction>(storm::RationalFunction const&) const;
template Add<double> DdManager::getIdentity<double>(storm::expressions::Variable const&) const;
template Add<uint_fast64_t> DdManager::getIdentity<uint_fast64_t>(storm::expressions::Variable const&) const;
template Add<storm::RationalNumber> DdManager::getIdentity<storm::RationalNumber>(storm::expressions::Variable const&) const;
template Add<storm::RationalFunction> DdManager::getIdentity<storm::RationalFunction>(storm::expressions::Variable const&) const;

}  // namespace dd
}  // namespace storm
