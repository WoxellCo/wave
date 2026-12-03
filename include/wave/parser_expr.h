#ifndef WAVE_PARSER_EXPR_H
#define WAVE_PARSER_EXPR_H

#include <wave/parser.h>

// mk: i think having a separation for pure expression parsing is much nicer

struct Wave_ParseResult Wave_ParserExpr_parse(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset,
    const uint8_t flags,
    const uint32_t min_bp,
    const enum Wave_TokenType start_token
);

uint32_t Wave_ParserExpr_binding_power_of(const enum Wave_TokenType token_type);

#endif // !WAVE_PARSER_EXPR_H
