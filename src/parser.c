#include <wave/ast.h>
#include <wave/ast_meta.h>
#include <wave/log.h>
#include <wave/string.h>
#include <wave/token.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <wave/parser.h>
#include <wave/parser_expr.h>

#include <wave/int_target.h>
#include <wave/macros/parser.h>

struct Wave_ParseResult Wave_Parser_parse(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset
) {
    struct Wave_ParseResult result = Wave_ParseResult_null;
    const struct Wave_ParseScanner scanner = {
        .context = params.context,
        .vector = params.vector,
        .vector_indexing_offset = vector_indexing_offset,
        .shift = &result.consumed_token_count
    };

    while (true) {
        const struct Wave_Token *const token = Wave_ParseScanner_next(scanner);

        if (token->type == Wave_TokenType_SEMICOLON) {
            continue;
        } else if (
            token->type == Wave_TokenType_EOF ||
            token->type == Wave_TokenType_EOX ||
            token->type == Wave_TokenType_RBRACE
        ) { // mk: end
            break;
        } else if (token->category == Wave_TokenCat_Keyword) {
            if (token->type == Wave_TokenType_FN) {
                const struct Wave_ParseResult fn_parse_result = Wave_Parser_parse_fn(
                    params,
                    vector_indexing_offset + result.consumed_token_count
                );
                result.consumed_token_count += fn_parse_result.consumed_token_count;
                PARSER_RES_FLAG_PROPAG(fn_parse_result);
            } else if (token->type == Wave_TokenType_STRUCT) {

            } else if (token->type == Wave_TokenType_LET) {
                
            } else if (token->type == Wave_TokenType_CONST) {
                
            }
        } else {
            const struct Wave_ParseResult expr_parse_result = Wave_Parser_parse_expr(
                params,
                vector_indexing_offset + result.consumed_token_count,
                0
            );
            result.consumed_token_count += expr_parse_result.consumed_token_count;
            PARSER_RES_FLAG_PROPAG(expr_parse_result);
        }
    }

    return result;
}

struct Wave_ParseResult Wave_Parser_parse_expr(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset,
    const uint8_t flags
) {
    return Wave_ParserExpr_parse(params, vector_indexing_offset, flags, 0, Wave_TokenType_NONE);
}

struct Wave_ParseResult Wave_Parser_parse_fn(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset
) {
    PARSER_INIT;
    const struct Wave_Token *token = Wave_ParseScanner_next(scanner);
    
    if (token->type != Wave_TokenType_FN) {
        if (!Wave_LogVector_push(
            params.context, params.messages,
            &(struct Wave_Log){
                .type = Wave_LogType_Error,
                .signal.type = Wave_LogSignalType_UnexpectedToken,
                .message = Wave_String_null
            }
        )) {
            result.flags |= Wave_Parser_LOG_ERROR;
        }
        return result;
    }

    struct Wave_AstNodeMeta_Fn fn_data = {0};

    token = Wave_ParseScanner_next(scanner);

    if (token->type == Wave_TokenType_LPAREN) { // mk: anon function `fn() -> i32`
        fn_data.flags |= Wave_AstNodeMeta_Fn_ANON;
    } else if (token->type == Wave_TokenType_ID) { // mk: `fn func()`
        token = Wave_ParseScanner_next(scanner);
        if (token->type != Wave_TokenType_LPAREN) {
            if (!Wave_LogVector_push(
                params.context,
                params.messages,
                &(struct Wave_Log){
                    .type = Wave_LogType_Error,
                    .signal.type = Wave_LogSignalType_UnexpectedToken,
                    .message = Wave_String_from(params.context, "expected a `(` after function identifier")
                }
            )) {
                result.flags |= Wave_Parser_LOG_ERROR;
            }
            return result;
        }
    } else { // mk: error
        if (!Wave_LogVector_push(
            params.context,
            params.messages,
            &(struct Wave_Log){
                .type = Wave_LogType_Error,
                .signal.type = Wave_LogSignalType_UnexpectedToken,
                .message = Wave_String_from(params.context, "expected an identifier or a `(` after `fn`")
            }
        )) {
            result.flags |= Wave_Parser_LOG_ERROR;
        }
        return result;
    }

    result.node = Wave_Ast_new_node(
        params.context,
        vector_indexing_offset,
        4
    );

    if (result.node.branches == NULL) {
        if (!Wave_LogVector_push(
            params.context,
            params.messages,
            &(struct Wave_Log){
                .type = Wave_LogType_Error,
                .signal.type = Wave_LogSignalType_InvalidAllocation,
                .message = Wave_String_from(params.context, "an error occurred during allocation of ast branch nodes for a function")
            }
        )) {
            result.flags |= Wave_Parser_CRITICAL_ERROR | Wave_Parser_LOG_ERROR;
            return result;
        }
    }

    // mk: here we parse the argument list
    

    return result;
}

struct Wave_ParseResult Wave_Parser_parse_decl(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset,
    const uint8_t flags
) {
    PARSER_INIT;

    const struct Wave_Token *token = Wave_ParseScanner_next(scanner);

    if (token->type != Wave_TokenType_ID) {
        PARSER_LOG(
            Wave_LogType_Error,
            Wave_LogSignalType_UnexpectedToken,
            Wave_String_from(params.context, "identifier expected at the beginning of declaration")
        );
        return result;
    }

    result.node = Wave_Ast_new_node(
        params.context,
        vector_indexing_offset + result.consumed_token_count,
        2
    );
    if (result.node.branches == NULL) {
        result.flags |= Wave_Parser_CRITICAL_ERROR;
        PARSER_LOG(
            Wave_LogType_Error,
            Wave_LogSignalType_InvalidAllocation,
            Wave_String_from(params.context, "failed to allocate memory for decl")
        );
        return result;
    }

    if (Wave_ParseScanner_peek(scanner)->type == Wave_TokenType_COLON) {
        result.consumed_token_count++;
    } else {
        goto jmp_parse_decl_assignment; // mk: i think it's the cleanest way to do it, using `goto` isn't inherently bad, there's just very few cases on where to do this
    }

    token = Wave_ParseScanner_next(scanner);

    // mk: `x: <expr>;` it's actually an expression that must return a type, but this expr should stop at `=`
    const struct Wave_ParseResult expr_parse_result = Wave_Parser_parse_expr(
        params,
        vector_indexing_offset + result.consumed_token_count,
        Wave_Parser_STOP_EXPR_AT_EQ
    );
    result.consumed_token_count += expr_parse_result.consumed_token_count;
    PARSER_RES_FLAG_PROPAG(expr_parse_result);

    // mk: not checked if pushed succesfully because we initially reserved 2 places, so it should be guaranteed to be executed correctly
    Wave_Ast_push_branch(params.context, &result.node, expr_parse_result.node);

    jmp_parse_decl_assignment:

    if (!(flags & Wave_Parser_NO_ASSIGN) && Wave_ParseScanner_peek(scanner)->type == Wave_TokenType_EQ) {
        result.consumed_token_count++;
    } else {
        return result;
    }

    // mk: if the flow reached here, that means the statement also makes an assignmend `let x: i32 = 7` or `let x = 7`
    const struct Wave_ParseResult ass_expr_parse_result = Wave_Parser_parse_expr(
        params,
        vector_indexing_offset + result.consumed_token_count,
        Wave_Parser_STOP_EXPR_AT_EQ
    );
    result.consumed_token_count += ass_expr_parse_result.consumed_token_count;
    PARSER_RES_FLAG_PROPAG(ass_expr_parse_result);

    PARSER_PUSH_OR_CRITICAL(
        ass_expr_parse_result.node,
        "failed to allocate memory for decl ast node pushback"
    );

    return result;
}

struct Wave_SubparseResult Wave_Parser_parse_decl_list(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset,
    struct Wave_AstNode *const node,
    const uint8_t flags,
    const enum Wave_TokenType terminator,
    size_t *const counter
) {
    SUBPARSER_INIT;
    
    while (true) {
        const struct Wave_Token *const token = Wave_ParseScanner_next(scanner);

        if (token->type == terminator) {
            result.consumed_token_count--;
            break;
        }

        if (token->type == Wave_TokenType_EOF) {
            result.flags |= Wave_Parser_INTERRUPT;
            PARSER_LOG(
                Wave_LogType_Error,
                Wave_LogSignalType_UnexpectedEndOfFile,
                Wave_String_from(params.context, "identifier or closing pattern for declaration list expected but found `<eof>`")
            );
            return result;
        }
        if (token->type == Wave_TokenType_EOX) {
            result.flags |= Wave_Parser_INTERRUPT;
            PARSER_LOG(
                Wave_LogType_Error,
                Wave_LogSignalType_UnexpectedEndOfExecution,
                Wave_String_from(params.context, "identifier or closing pattern for declaration list expected but found `<eox>`")
            );
            return result;
        }
        
        if (token->type == Wave_TokenType_COMMA) {
            PARSER_LOG(
                Wave_LogType_Error,
                Wave_LogSignalType_UnexpectedToken,
                Wave_String_from(params.context, "empty definition elements are not allowed")
            );
            continue;
        }

        if (token->type == Wave_TokenType_ID) {

        } else if (token->type == Wave_TokenType_SELF) {
            if (flags & Wave_Parser_NO_SELF) {
                PARSER_LOG(
                    Wave_LogType_Error,
                    Wave_LogSignalType_UnexpectedToken,
                    Wave_String_from(params.context, "`self` is not allowed here")
                );
            } else if (*counter == 0) {
                PARSER_LOG(
                    Wave_LogType_Error,
                    Wave_LogSignalType_UnexpectedToken,
                    Wave_String_from(params.context, "`self` can be the first member only")
                );
            } else {
                const struct Wave_ParseResult decl_parse_result = Wave_Parser_parse_decl(
                    params,
                    vector_indexing_offset + result.consumed_token_count,
                    (flags & Wave_Parser_NO_DEFAULT) ? Wave_Parser_NO_ASSIGN : 0
                );
                result.consumed_token_count += decl_parse_result.consumed_token_count;
                PARSER_RES_FLAG_PROPAG(decl_parse_result);
                SUBPARSER_PUSH_OR_CRITICAL(
                    node,
                    decl_parse_result.node,
                    "an error occurred while pushing ast node for member list"
                );
            }
        } else {
            PARSER_LOG(
                Wave_LogType_Error,
                Wave_LogSignalType_UnexpectedToken,
                Wave_String_from(params.context, "definition list must begin with an identifier")
            );
            return result;
        }

        if (Wave_ParseScanner_peek(scanner)->type == Wave_TokenType_COMMA) {
            result.consumed_token_count++;
        }
        (*counter)++;
    }

    return result;
}

// mk: difference between a `tuple` and `decl_list`? well, they're similar but `decl_list` is embedded directly in another parser and doesn't care about boundaries `x: i32, y`, meanwhile `tuple` is one independent block of expressions `(x as f32, y, i32)`
struct Wave_ParseResult Wave_Parser_parse_tuple(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset
) {
    PARSER_INIT;
    const struct Wave_Token *token = Wave_ParseScanner_next(scanner);

    if (!(
        token->type == Wave_TokenType_LPAREN ||
        token->type == Wave_TokenType_LBRACK ||
        token->type == Wave_TokenType_LBRACE
    )) { // mk: a tuple must begin with one of these: `(`, `[`, `{`
        PARSER_LOG(
            Wave_LogType_Error,
            Wave_LogSignalType_UnexpectedToken,
            Wave_String_from(params.context, "a tuple must be delimited by `()` or `[]` or `{}`")
        );
        return result;
    }

    result.node = Wave_Ast_new_node(
        params.context,
        vector_indexing_offset,
        2
    );

    if (result.node.branches == NULL) {
        result.flags |= Wave_Parser_CRITICAL_ERROR;
        PARSER_LOG(
            Wave_LogType_Error,
            Wave_LogSignalType_InvalidAllocation,
            Wave_String_from(params.context, "an error occurred during memory allocation of ast branch nodes for tuple")
        );
        return result;
    }

    while (true) {
        token = Wave_ParseScanner_next(scanner);
        if (token->type == Wave_TokenType_COMMA) { // mk: error: invalid comma `(,)`
            PARSER_LOG(
                Wave_LogType_Error,
                Wave_LogSignalType_UnexpectedToken,
                Wave_String_from(params.context, "unexpected comma in tuple")
            );
        } else if (
            token->type == Wave_TokenType_RPAREN ||
            token->type == Wave_TokenType_RBRACK ||
            token->type == Wave_TokenType_RBRACE
        ) { // mk: closing tuple, needs to check if the closing token matches with the starting token
            const struct Wave_Token *const opening = &params.vector.tokens[vector_indexing_offset];
            if ((opening->type == Wave_TokenType_LPAREN
                && token->type == Wave_TokenType_RPAREN) ||
                (opening->type == Wave_TokenType_LBRACK
                && token->type == Wave_TokenType_RBRACK) ||
                (opening->type == Wave_TokenType_LBRACE
                && token->type == Wave_TokenType_RBRACE)) {
                return result;
            }
            char expected_char = opening->type == Wave_TokenType_LPAREN ? ')'
                               : opening->type == Wave_TokenType_LBRACK ? ']'
                               :                                          '}';
            char msg[64];
            snprintf(msg, 64, "unmatched closing token for tuple, did you mean `%c`?", expected_char);
            PARSER_LOG(
                Wave_LogType_Error,
                Wave_LogSignalType_UnexpectedToken,
                Wave_String_from(params.context, msg)
            );
        } else {
            const struct Wave_ParseResult expr_parse_result = Wave_Parser_parse_expr(
                params,
                vector_indexing_offset + result.consumed_token_count,
                0
            );
            result.flags = expr_parse_result.flags;
            if (result.flags & Wave_Parser_CRITICAL_ERROR) {
                return result;
            }

            PARSER_PUSH_OR_CRITICAL(
                expr_parse_result.node,
                "an error occurred during memory allocation of ast branch nodes for tuple"
            );

            if (Wave_ParseScanner_peek(scanner)->type == Wave_TokenType_COMMA) {
                result.consumed_token_count++;
            }
        }
    }

    return result;
}

inline const struct Wave_Token *Wave_ParseScanner_peek(
    const struct Wave_ParseScanner scanner
) {
    return Wave_ParseScanner_peek_ahead(scanner, 0);
}

inline const struct Wave_Token *Wave_ParseScanner_peek_ahead(
    const struct Wave_ParseScanner scanner,
    const size_t offset
) {
    return &scanner.vector.tokens[scanner.vector_indexing_offset + (*scanner.shift) + offset];
}

inline const struct Wave_Token *Wave_ParseScanner_next(
    const struct Wave_ParseScanner scanner
) {
    const struct Wave_Token *const token = &scanner.vector.tokens[scanner.vector_indexing_offset + (*scanner.shift)];
    (*scanner.shift)++;
    return token;
}

// mk: check if for example a function is declared as independent `fn f() -> i32 { 5 }` or inside an expression `const f = fn () -> i32;`
inline bool Wave_Parser_is_independent(
    const struct Wave_ParseScanner scanner
) {
    const struct Wave_Token *token = Wave_ParseScanner_peek(scanner);
    if (token->type != Wave_TokenType_FN &&
        token->type != Wave_TokenType_STRUCT &&
        token->type != Wave_TokenType_TYPE
    ) {
        return false;
    }

    token = Wave_ParseScanner_peek_ahead(scanner, 1);
    return token->type == Wave_TokenType_ID;
}
