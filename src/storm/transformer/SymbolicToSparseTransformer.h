#pragma once

#include "storm/logic/Formula.h"
#include "storm/models/sparse/Ctmc.h"
#include "storm/models/sparse/Dtmc.h"
#include "storm/models/sparse/MarkovAutomaton.h"
#include "storm/models/sparse/Mdp.h"
#include "storm/models/symbolic/Ctmc.h"
#include "storm/models/symbolic/Dtmc.h"
#include "storm/models/symbolic/MarkovAutomaton.h"
#include "storm/models/symbolic/Mdp.h"

#include "storm/dd/Odd.h"

namespace storm {
namespace transformer {

template<typename ValueType>
class SymbolicDtmcToSparseDtmcTransformer {
   public:
    std::shared_ptr<storm::models::sparse::Dtmc<ValueType>> translate(
        storm::models::symbolic::Dtmc<ValueType> const& symbolicDtmc,
        std::vector<std::shared_ptr<storm::logic::Formula const>> const& formulas = std::vector<std::shared_ptr<storm::logic::Formula const>>());
    storm::dd::Odd const& getOdd() const;

   private:
    storm::dd::Odd odd;
};

template<typename ValueType>
class SymbolicMdpToSparseMdpTransformer {
   public:
    static std::shared_ptr<storm::models::sparse::Mdp<ValueType>> translate(
        storm::models::symbolic::Mdp<ValueType> const& symbolicMdp,
        std::vector<std::shared_ptr<storm::logic::Formula const>> const& formulas = std::vector<std::shared_ptr<storm::logic::Formula const>>());
};

template<typename ValueType>
class SymbolicCtmcToSparseCtmcTransformer {
   public:
    static std::shared_ptr<storm::models::sparse::Ctmc<ValueType>> translate(
        storm::models::symbolic::Ctmc<ValueType> const& symbolicCtmc,
        std::vector<std::shared_ptr<storm::logic::Formula const>> const& formulas = std::vector<std::shared_ptr<storm::logic::Formula const>>());
};

template<typename ValueType>
class SymbolicMaToSparseMaTransformer {
   public:
    static std::shared_ptr<storm::models::sparse::MarkovAutomaton<ValueType>> translate(
        storm::models::symbolic::MarkovAutomaton<ValueType> const& symbolicMa,
        std::vector<std::shared_ptr<storm::logic::Formula const>> const& formulas = std::vector<std::shared_ptr<storm::logic::Formula const>>());
};
}  // namespace transformer
}  // namespace storm
