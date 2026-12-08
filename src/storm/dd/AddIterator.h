#pragma once

#include <utility>

#include "storm/dd/Handle.h"
#include "storm/dd/cudd/CuddAddIterator.h"
#include "storm/dd/impl/AddIteratorImpl.h"
#include "storm/dd/sylvan/SylvanAddIterator.h"
#include "storm/expressions/SimpleValuation.h"

namespace storm {
namespace dd {

/*!
 * An iterator over the (valuation, value) pairs of an ADD of a backend that is chosen at runtime.
 * Every method forwards to the implementation (AddIteratorImpl) of the backend.
 */
template<typename ValueType>
class AddIterator {
   public:
    // Default-instantiate the constructor.
    AddIterator() = default;

    // Forbid copy-construction and copy assignment, because ownership of the internal pointer is unclear then.
    AddIterator(AddIterator const& other) = delete;
    AddIterator& operator=(AddIterator const& other) = delete;

    // Provide move-construction and move-assignment, though.
    AddIterator(AddIterator&& other) = default;
    AddIterator& operator=(AddIterator&& other) = default;

    /*!
     * Creates a handle for the given implementation iterator.
     *
     * @param impl The implementation iterator of one of the backends.
     */
    template<DdType T>
    AddIterator(storm::dd::AddIteratorImpl<T, ValueType>&& impl) : impl_(std::move(impl)) {
        // Intentionally left empty.
    }

    /*!
     * Moves the iterator one position forward.
     */
    AddIterator& operator++() {
        std::visit([](auto& impl) { ++impl; }, impl_);
        return *this;
    }

    /*!
     * Returns a pair consisting of a valuation of meta variables and the value to which this valuation is
     * mapped. Note that the result is returned by value.
     *
     * @return A pair of a valuation and the function value.
     */
    std::pair<storm::expressions::SimpleValuation, ValueType> operator*() const {
        return std::visit([](auto const& impl) { return *impl; }, impl_);
    }

    /*!
     * Compares the iterator with the given one. Two iterators are considered equal when all their underlying
     * data members are the same or they both are at their end.
     * Throws if the iterators belong to different backends.
     *
     * @param other The iterator with which to compare.
     * @return True if the two iterators are considered equal.
     */
    bool operator==(AddIterator const& other) const {
        STORM_LOG_THROW(impl_.index() == other.impl_.index(), storm::exceptions::InvalidArgumentException, "The iterators belong to different DD libraries.");
        return std::visit(
            [&]<DdType T>(storm::dd::AddIteratorImpl<T, ValueType> const& impl) {
                return impl == std::get<storm::dd::AddIteratorImpl<T, ValueType>>(other.impl_);
            },
            impl_);
    }

    /*!
     * Compares the iterator with the given one. Two iterators are considered unequal iff they are not
     * considered equal.
     *
     * @param other The iterator with which to compare.
     * @return True if the two iterators are considered unequal.
     */
    bool operator!=(AddIterator const& other) const {
        return !(*this == other);
    }

   private:
    // The implementation iterator that depends on the chosen library.
    detail::AddIteratorVariant<ValueType> impl_;
};

}  // namespace dd
}  // namespace storm
