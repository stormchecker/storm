#pragma once

#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <variant>

#include "storm/dd/Add.h"
#include "storm/dd/Bdd.h"
#include "storm/dd/DdManager.h"
#include "storm/dd/DdMetaVariable.h"
#include "storm/dd/Handle.h"

/*!
 * Generic forwarding of the methods of the runtime-backend facades to the implementation classes (BddImpl, AddImpl, ...) of the backend a handle holds.
 * Only used in the implementation files of the facades.
 */
namespace storm {
namespace dd {
namespace detail {

/// The requirement of a forwarded method on the backend: Support::check<T> is true if backend T can execute it.
struct NoRequirement {
    template<DdType T>
    static constexpr bool check = true;
};

template<typename ValueType>
struct ValueTypeSupport {
    template<DdType T>
    static constexpr bool check = BackendTraits<T>::template supportsValueType<ValueType>;
};

/// Value type support and support for undefined values.
template<typename ValueType>
struct UndefinedSupport {
    template<DdType T>
    static constexpr bool check = BackendTraits<T>::template supportsValueType<ValueType> && BackendTraits<T>::hasUndefined;
};

/// Marker: the result type is deduced from the call.
struct Deduce {};

/// The implementation class of an alternative of an implementation variant (the managers are held by pointer).
template<typename Alt>
struct ImplClass {
    using type = Alt;
};
template<typename X>
struct ImplClass<std::unique_ptr<X>> {
    using type = X;
};

template<typename Alt>
inline constexpr DdType altDdType = ImplTraits<typename ImplClass<std::remove_cvref_t<Alt>>::type>::ddType;

template<typename Alt>
decltype(auto) deref(Alt&& alt) {
    if constexpr (std::is_same_v<typename ImplClass<std::remove_cvref_t<Alt>>::type, std::remove_cvref_t<Alt>>) {
        return std::forward<Alt>(alt);
    } else {
        return *alt;
    }
}

/// The type of the facade result for the result R of the implementation: references to plain objects are passed on, everything else is lifted by value.
template<typename R>
struct Wrapped {
    using type = Lifted<R>;
};
template<>
struct Wrapped<void> {
    using type = void;
};
template<typename R>
    requires(std::is_lvalue_reference_v<R> && !ImplTraits<std::remove_cvref_t<R>>::isImpl)
struct Wrapped<R> {
    using type = R;
};

template<typename Ret, typename F, typename Alt, typename... Args>
struct ResultOf {
    using type = Ret;
};
template<typename F, typename Alt, typename... Args>
struct ResultOf<Deduce, F, Alt, Args...> {
    using type = typename Wrapped<decltype(std::declval<F&>()(deref(std::declval<Alt&>()), unwrap<altDdType<Alt>>(std::declval<Args>())...))>::type;
};

/*!
 * Calls a method on the implementation of the backend the given handle variant holds, if the backend satisfies a requirement.
 *
 * @tparam Ret The facade result type, or Deduce to deduce it from the call.
 * @tparam Support The requirement on the backend: a type with a `template<DdType T> static constexpr bool check` (NoRequirement,
 *                 ValueTypeSupport<V>, UndefinedSupport<V>).
 * @param manager The facade manager that owns lifted results. May be nullptr if the result is not lifted.
 * @param variant The implementation variant (impl_) of the handle the method is called on.
 * @param f The call, usually STORM_DD_CALL(method) or STORM_DD_CALL_T(method, templateArgs...).
 * @param args The arguments of the method; facade arguments are unwrapped.
 */
template<typename Ret, typename Support, typename Variant, typename F, typename... Args>
decltype(auto) forwardIf(DdManager const* manager, Variant&& variant, F&& f, Args&&... args) {
    return std::visit(
        [&]<typename Alt>(Alt&& alt) -> typename ResultOf<Ret, std::remove_reference_t<F>, std::remove_reference_t<Alt>, Args...>::type {
            constexpr DdType T = altDdType<Alt>;
            if constexpr (Support::template check<T>) {
                using Result = decltype(f(deref(alt), unwrap<T>(std::forward<Args>(args))...));
                if constexpr (std::is_void_v<Result>) {
                    f(deref(alt), unwrap<T>(std::forward<Args>(args))...);
                } else if constexpr (std::is_same_v<typename Wrapped<Result>::type, Result>) {
                    return f(deref(alt), unwrap<T>(std::forward<Args>(args))...);
                } else {
                    return lift(f(deref(alt), unwrap<T>(std::forward<Args>(args))...), manager);
                }
            } else {
                STORM_LOG_THROW_UNCONDITIONALLY(storm::exceptions::NotSupportedException, "The selected DD library does not support the requested value type.");
            }
        },
        std::forward<Variant>(variant));
}

/*!
 * Calls a method on the implementation of the held backend and returns its result, lifted into the facade type.
 * Facade arguments are unwrapped to the implementation objects of the same backend; mixing backends throws an exception.
 *
 * @param manager The facade manager that owns lifted results.
 * @param variant The implementation variant (impl_) of the handle the method is called on.
 * @param f The call, usually STORM_DD_CALL(method).
 * @param args The arguments of the method; facade arguments are unwrapped.
 * @return The result of the method; implementation objects are lifted into facades (Bdd, Add<V>, ...).
 */
template<typename Variant, typename F, typename... Args>
decltype(auto) forward(DdManager const* manager, Variant&& variant, F&& f, Args&&... args) {
    return forwardIf<Deduce, NoRequirement>(manager, std::forward<Variant>(variant), std::forward<F>(f), std::forward<Args>(args)...);
}

/*!
 * Calls a method on the implementation of the held backend and discards its result.
 *
 * @param variant The implementation variant (impl_) of the handle the method is called on.
 * @param f The call, usually STORM_DD_CALL(method).
 * @param args The arguments of the method; facade arguments are unwrapped.
 */
template<typename Variant, typename F, typename... Args>
void call(Variant&& variant, F&& f, Args&&... args) {
    std::visit(
        [&]<typename Alt>(Alt&& alt) -> void {
            [[maybe_unused]] constexpr DdType T = altDdType<Alt>;
            f(deref(alt), unwrap<T>(std::forward<Args>(args))...);
        },
        std::forward<Variant>(variant));
}

/*!
 * Like forward, but for methods templated on a value type that the held backend may not support.
 *
 * @tparam Ret The facade result type. Must be given explicitly as it cannot be deduced from the unsupported backends.
 * @tparam ValueType The value type the held backend must support.
 * @param manager The facade manager that owns lifted results.
 * @param variant The implementation variant (impl_) of the handle the method is called on.
 * @param f The call, usually STORM_DD_CALL_T(method, ValueType).
 * @param args The arguments of the method; facade arguments are unwrapped.
 */
template<typename Ret, typename ValueType, typename Variant, typename F, typename... Args>
decltype(auto) forwardSupporting(DdManager const* manager, Variant&& variant, F&& f, Args&&... args) {
    return forwardIf<Ret, ValueTypeSupport<ValueType>>(manager, std::forward<Variant>(variant), std::forward<F>(f), std::forward<Args>(args)...);
}

}  // namespace detail
}  // namespace dd
}  // namespace storm

/// The call of a method of the implementation, to be passed to the forward functions.
#define STORM_DD_CALL(method) [](auto& self_, auto&&... args_) -> decltype(auto) { return self_.method(std::forward<decltype(args_)>(args_)...); }

/// The call of a method template of the implementation with the given template arguments.
#define STORM_DD_CALL_T(method, ...) \
    [](auto& self_, auto&&... args_) -> decltype(auto) { return self_.template method<__VA_ARGS__>(std::forward<decltype(args_)>(args_)...); }
