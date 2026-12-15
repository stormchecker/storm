#pragma once

#include <memory>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "storm/dd/DdType.h"
#include "storm/dd/backend/BackendTraits.h"
#include "storm/dd/backend/DdBackends.h"
#include "storm/exceptions/InvalidArgumentException.h"
#include "storm/exceptions/NotSupportedException.h"
#include "storm/utility/macros.h"

/*!
 * Runtime-backend handle layer.
 *
 * A facade holds a std::variant over the DD backends registered in RegisteredDdTypes and forwards each method to the matching alternative.
 * Mixing handles of different backends throws an exception.
 */
namespace storm {
namespace dd {
// The DdType-templated classes
template<DdType LibraryType>
class BddImpl;
template<DdType LibraryType, typename ValueType>
class AddImpl;
template<DdType LibraryType>
class DdManagerImpl;
template<DdType LibraryType>
class DdMetaVariableImpl;
template<DdType LibraryType, typename ValueType>
class AddIteratorImpl;

// Forward declarations
class Bdd;
template<typename ValueType>
class Add;
class DdManager;
class DdMetaVariable;
template<typename ValueType>
class AddIterator;

namespace detail {

template<typename... Ts>
struct Types {};

template<typename List>
struct ToVariant;
template<typename... Ts>
struct ToVariant<Types<Ts...>> {
    using type = std::variant<Ts...>;
};

/// Collects X<T, ValueType> (for the template X given by the tag) of all backends T that support ValueType.
/// Recursive definition over list of DdType
template<template<DdType, typename> class X, typename ValueType, typename Accepted, DdType... Rest>
struct Filter {
    using type = Accepted;
};
template<template<DdType, typename> class X, typename ValueType, typename... Accepted, DdType First, DdType... Rest>
struct Filter<X, ValueType, Types<Accepted...>, First, Rest...> {
    using next = std::conditional_t<BackendTraits<First>::template supportsValueType<ValueType>, Types<Accepted..., X<First, ValueType>>, Types<Accepted...>>;
    using type = typename Filter<X, ValueType, next, Rest...>::type;
};

/// Set the alternatives of different Dd libraries
template<typename List>
struct Alternatives;
template<DdType... Ts>
struct Alternatives<DdTypeList<Ts...>> {
    using Bdd = std::variant<storm::dd::BddImpl<Ts>...>;
    using Manager = std::variant<std::unique_ptr<storm::dd::DdManagerImpl<Ts>>...>;
    using MetaVariable = std::variant<storm::dd::DdMetaVariableImpl<Ts>...>;
    template<typename ValueType>
    using Add = typename ToVariant<typename Filter<storm::dd::AddImpl, ValueType, Types<>, Ts...>::type>::type;
    template<typename ValueType>
    using AddIterator = typename ToVariant<typename Filter<storm::dd::AddIteratorImpl, ValueType, Types<>, Ts...>::type>::type;
};

using Registered = Alternatives<RegisteredDdTypes>;
using BddVariant = Registered::Bdd;
using ManagerVariant = Registered::Manager;
using MetaVariableVariant = Registered::MetaVariable;
template<typename ValueType>
using AddVariant = Registered::Add<ValueType>;
template<typename ValueType>
using AddIteratorVariant = Registered::AddIterator<ValueType>;

/// Whether a type is an implementation class and, if so, its DdType.
template<typename Impl>
struct ImplTraits {
    static constexpr bool isImpl = false;
};
template<DdType T>
struct IsImplOf {
    static constexpr bool isImpl = true;
    static constexpr DdType ddType = T;
};
template<DdType T>
struct ImplTraits<storm::dd::BddImpl<T>> : IsImplOf<T> {};
template<DdType T, typename V>
struct ImplTraits<storm::dd::AddImpl<T, V>> : IsImplOf<T> {};
template<DdType T>
struct ImplTraits<storm::dd::DdManagerImpl<T>> : IsImplOf<T> {};
template<DdType T>
struct ImplTraits<storm::dd::DdMetaVariableImpl<T>> : IsImplOf<T> {};
template<DdType T, typename V>
struct ImplTraits<storm::dd::AddIteratorImpl<T, V>> : IsImplOf<T> {};

/// Grants the handle layer access to the implementation variants of the handles.
struct Access {
    template<typename H>
    static auto& impl(H& handle) {
        return handle.impl_;
    }
    template<typename H>
    static auto const& impl(H const& handle) {
        return handle.impl_;
    }
};

template<typename T>
struct IsHandle : std::false_type {};
template<>
struct IsHandle<Bdd> : std::true_type {};
template<typename V>
struct IsHandle<Add<V>> : std::true_type {};
template<>
struct IsHandle<DdManager> : std::true_type {};
template<typename T>
struct IsHandle<std::vector<T>> : IsHandle<T> {};
template<typename T>
inline constexpr bool IsHandleV = IsHandle<std::remove_cvref_t<T>>::value;

// Functions to go from facade to implementation (unwrap) and vice versa (lift).

/// unwrap<T>(x) returns the implementation object of backend T for a handle argument.
/// It throws if the handle belongs to another backend. All other arguments are passed through.
/// The overloads for handles are defined together with the handle classes.
template<DdType T, typename X>
    requires(!IsHandleV<X>)
decltype(auto) unwrap(X&& x) {
    return std::forward<X>(x);
}

/// Lift<X>::apply(x, manager): the handle for an implementation object y; other results are passed through.
template<typename X>
struct Lift {
    template<typename Y>
    static Y&& apply(Y&& y, DdManager const*) {
        return std::forward<Y>(y);
    }
};
template<typename Y>
decltype(auto) lift(Y&& y, DdManager const* manager) {
    return Lift<std::remove_cvref_t<Y>>::apply(std::forward<Y>(y), manager);
}
template<typename X>
using Lifted = std::remove_cvref_t<decltype(lift(std::declval<X>(), nullptr))>;

template<typename X>
    requires ImplTraits<X>::isImpl
struct Lift<std::vector<X>> {
    static std::vector<Lifted<X>> apply(std::vector<X>&& v, DdManager const* manager) {
        std::vector<Lifted<X>> result;
        result.reserve(v.size());
        for (auto& x : v) {
            result.push_back(lift(std::move(x), manager));
        }
        return result;
    }
};

}  // namespace detail
}  // namespace dd
}  // namespace storm
