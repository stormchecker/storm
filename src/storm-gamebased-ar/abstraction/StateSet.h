#pragma once

namespace storm::gbar {
namespace abstraction {

class SymbolicStateSet;

class StateSet {
   public:
    virtual ~StateSet() = default;

    virtual bool isSymbolic() const;

    SymbolicStateSet const& asSymbolicStateSet() const;

    SymbolicStateSet& asSymbolicStateSet();
};

}  // namespace abstraction
}  // namespace storm::gbar
