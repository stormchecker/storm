#pragma once

#include <memory>

#include "storm/models/sparse/Model.h"
#include "storm/models/symbolic/Model.h"

#include "storm/transformer/bisimulation/dd/BisimulationOptions.h"
#include "storm/transformer/bisimulation/dd/Partition.h"
#include "storm/transformer/bisimulation/dd/PreservationInformation.h"
#include "storm/transformer/bisimulation/dd/QuotientFormat.h"

namespace storm {
namespace dd {
namespace bisimulation {

template<typename ValueType, typename ExportValueType = ValueType>
class QuotientExtractor {
   public:
    QuotientExtractor(storm::dd::bisimulation::QuotientFormat const& quotientFormat, BisimulationOptions const& bisimulationOptions);

    std::shared_ptr<storm::models::Model<ExportValueType>> extract(storm::models::symbolic::Model<ValueType> const& model,
                                                                   Partition<ValueType> const& partition,
                                                                   PreservationInformation<ValueType> const& preservationInformation);

   private:
    std::shared_ptr<storm::models::sparse::Model<ExportValueType>> extractSparseQuotient(storm::models::symbolic::Model<ValueType> const& model,
                                                                                         Partition<ValueType> const& partition,
                                                                                         PreservationInformation<ValueType> const& preservationInformation);

    std::shared_ptr<storm::models::symbolic::Model<ExportValueType>> extractDdQuotient(storm::models::symbolic::Model<ValueType> const& model,
                                                                                       Partition<ValueType> const& partition,
                                                                                       PreservationInformation<ValueType> const& preservationInformation);
    std::shared_ptr<storm::models::symbolic::Model<ExportValueType>> extractQuotientUsingBlockVariables(
        storm::models::symbolic::Model<ValueType> const& model, Partition<ValueType> const& partition,
        PreservationInformation<ValueType> const& preservationInformation);
    std::shared_ptr<storm::models::symbolic::Model<ExportValueType>> extractQuotientUsingOriginalVariables(
        storm::models::symbolic::Model<ValueType> const& model, Partition<ValueType> const& partition,
        PreservationInformation<ValueType> const& preservationInformation);

    bool useRepresentatives;
    bool useOriginalVariables;
    storm::dd::bisimulation::QuotientFormat quotientFormat;
};

}  // namespace bisimulation
}  // namespace dd
}  // namespace storm
