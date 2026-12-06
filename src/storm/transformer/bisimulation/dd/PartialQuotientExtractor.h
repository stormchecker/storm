#pragma once

#include <memory>

#include "storm/models/sparse/Model.h"
#include "storm/models/symbolic/Model.h"

#include "storm/transformer/bisimulation/dd/Partition.h"
#include "storm/transformer/bisimulation/dd/PreservationInformation.h"
#include "storm/transformer/bisimulation/dd/QuotientFormat.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType, typename ExportValueType = ValueType>
class PartialQuotientExtractor {
   public:
    PartialQuotientExtractor(storm::models::symbolic::Model<ValueType> const& model, storm::dd::bisimulation::QuotientFormat const& quotientFormat);

    std::shared_ptr<storm::models::Model<ExportValueType>> extract(Partition<ValueType> const& partition,
                                                                   PreservationInformation<ValueType> const& preservationInformation);

   private:
    std::shared_ptr<storm::models::symbolic::Model<ExportValueType>> extractDdQuotient(Partition<ValueType> const& partition,
                                                                                       PreservationInformation<ValueType> const& preservationInformation);

    // The model for which to compute the partial quotient.
    storm::models::symbolic::Model<ValueType> const& model;

    storm::dd::bisimulation::QuotientFormat quotientFormat;
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
