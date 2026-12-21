#pragma once

#include "storm-parsers/parser/SpiritParserDefinitions.h"

namespace storm::parser {

// Matches segments with dot in-between.
// A segment must start with a letter or underscore and then allows letters, numbers and underscore.
// Each dot must be followed by a segment.
// A leading dot is accepted (if followed by a segment).
inline auto identifierParser() {
    auto const segment = qi::copy((qi::alpha | qi::char_('_')) >> *(qi::alnum | qi::char_('_')));
    return qi::copy(qi::as_string[qi::raw[qi::lexeme[-qi::lit('.') >> (segment % qi::lit('.'))]]]);
}

}  // namespace storm::parser
