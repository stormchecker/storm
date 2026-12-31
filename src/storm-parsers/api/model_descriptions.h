#pragma once

#include <boost/optional.hpp>
#include <map>
#include <string>
#include <vector>

#include "storm-parsers/storm-parsers-api.h"

namespace storm {
namespace prism {
class Program;
}
namespace jani {
class Model;
class ModelFeatures;
class Property;
}  // namespace jani

namespace api {

STORM_PARSERS_API storm::prism::Program parseProgram(std::string const& filename, bool prismCompatibility = false, bool simplify = true);

/*!
 * Parses a JANI model and its properties from a file (parseJaniModel) or a string (parseJaniModelFromString).
 * @param allowedFeatures If given, the model features that are not in this set are eliminated.
 * @param propertyFilter If given, only the properties with these names are returned. All properties are parsed, unless the filter is empty.
 * @param skipUnsupportedProperties If true, properties that the parser does not support are skipped with a warning.
 *        Otherwise, the first one that the filter selects raises a NotSupportedException with the name of the property and the reason, and a name in the
 *        filter that no property has raises an InvalidArgumentException.
 */
STORM_PARSERS_API std::pair<storm::jani::Model, std::vector<storm::jani::Property>> parseJaniModel(
    std::string const& filename, boost::optional<std::vector<std::string>> const& propertyFilter = boost::none, bool skipUnsupportedProperties = true);
STORM_PARSERS_API std::pair<storm::jani::Model, std::vector<storm::jani::Property>> parseJaniModel(
    std::string const& filename, storm::jani::ModelFeatures const& allowedFeatures,
    boost::optional<std::vector<std::string>> const& propertyFilter = boost::none, bool skipUnsupportedProperties = true);
STORM_PARSERS_API std::pair<storm::jani::Model, std::vector<storm::jani::Property>> parseJaniModelFromString(
    std::string const& jsonstring, boost::optional<std::vector<std::string>> const& propertyFilter = boost::none, bool skipUnsupportedProperties = true);
STORM_PARSERS_API std::pair<storm::jani::Model, std::vector<storm::jani::Property>> parseJaniModelFromString(
    std::string const& jsonstring, storm::jani::ModelFeatures const& allowedFeatures,
    boost::optional<std::vector<std::string>> const& propertyFilter = boost::none, bool skipUnsupportedProperties = true);
STORM_PARSERS_API void simplifyJaniModel(storm::jani::Model& model, std::vector<storm::jani::Property>& properties,
                                         storm::jani::ModelFeatures const& supportedFeatures);

}  // namespace api
}  // namespace storm
