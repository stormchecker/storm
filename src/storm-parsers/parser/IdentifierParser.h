#pragma once

#include "storm-parsers/parser/SpiritParserDefinitions.h"

namespace storm::parser {

// Keep the optional leading dot used for JANI variables. Every segment must start
// with a letter or underscore so that .5 stays numeric and lo..hi stays a range.
inline auto identifierParser() {
    auto const segment = qi::copy((qi::alpha | qi::char_('_')) >> *(qi::alnum | qi::char_('_')));
    return qi::copy(qi::as_string[qi::raw[qi::lexeme[-qi::lit('.') >> (segment % qi::lit('.'))]]]);
}

}  // namespace storm::parser
