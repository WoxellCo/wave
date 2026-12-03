#include <wave/parser_expr.h>
#include <wave/macros/parser.h>

inline uint32_t Wave_ParserExpr_binding_power_of(const enum Wave_TokenType token_type) {
    switch (token_type) {
    case Wave_TokenType_AWA:
        return 9000;
    case Wave_TokenType_MUL:
    case Wave_TokenType_DIV:
        return 120;
    case Wave_TokenType_ADD:
    case Wave_TokenType_MIN:
        return 110;
    default:
        return 0;
    }
}

struct Wave_ParseResult Wave_ParserExpr_parse(
    const struct Wave_ParseParams params,
    const size_t vector_indexing_offset,
    const uint8_t flags,
    const uint32_t min_bp,
    const enum Wave_TokenType start_token
) {
    (void)start_token;
    (void)min_bp;

    struct Wave_ParseResult result = Wave_ParseResult_null;
    const struct Wave_ParseScanner scanner = {
        .context = params.context,
        .vector = params.vector,
        .vector_indexing_offset = vector_indexing_offset,
        .shift = &result.consumed_token_count
    };
    //size_t *const i = scanner.shift;

    bool is_last_token_not_an_operator = false;
    enum Wave_TokenType last_token_type = Wave_TokenType_NONE;

    while (true) {
        const struct Wave_Token* const token = Wave_ParseScanner_next(scanner);

        if (token->type == Wave_TokenType_EQ && (flags & Wave_Parser_STOP_EXPR_AT_EQ)) {
            result.consumed_token_count--;
            if (!is_last_token_not_an_operator &&
                last_token_type != Wave_TokenType_RANGE
                //last_token != Wave_TokenType_RANGEI // mk: this one would be a syntax error cause it requires the upper bound
                ) { // mk: error: expressions cannot end with a trailing operator
                PARSER_LOG(
                    Wave_LogType_Error,
                    Wave_LogSignalType_UnexpectedToken,
                    Wave_String_from(params.context, "expression cannot end with a trailing operator")
                );
                return result;
            }
            break;
        }

        // mk: handle every single token that can be in an expression
        if (token->category == Wave_TokenCat_Operator) { // mk: operators
            if (!is_last_token_not_an_operator) {
                if ( // mk: the following are unary operators (can do `+ - - + - 5`), highest binding power
                    token->type == Wave_TokenType_ADD ||
                    token->type == Wave_TokenType_MIN ||
                    token->type == Wave_TokenType_NOT
                    ) {

                }
                else { // mk: unexpected token error
                    PARSER_LOG(
                        Wave_LogType_Error,
                        Wave_LogSignalType_UnexpectedToken,
                        Wave_String_from(params.context, "unexpected operator in expression")
                    );
                    return result;
                }
            }
        }
        else if (token->type == Wave_TokenType_LIT_NUM) { // mk: numbers

        }
        else if (token->type == Wave_TokenType_ID) { // mk: variable or function call

        }
        else if (token->type == Wave_TokenType_LIT_STR) { // mk: string

        }
        else if (token->type == Wave_TokenType_LIT_FSTR) { // mk: string interpolation

        }
        else if (token->category == Wave_TokenCat_Keyword) {
            if (token->type == Wave_TokenType_AS) { // mk: `let a = 2 as f64;`

            }
            else if (token->type == Wave_TokenType_TYPEOF) { // mk: `let d: type = i32 | typeof(a)`

            }
            else if (token->type == Wave_TokenType_FN) { // mk: `let f: fn (i32) = fn (x: i32) { x + 5 };`

            }
            else if (token->type == Wave_TokenType_STRUCT) { // mk: `let t: type = i32 | struct { x: i32 };`

            }
            else if (token->type == Wave_TokenType_IF) { // mk: `let x = 2 + if true { 2 } else { 0 };`

            }
            else if (token->type == Wave_TokenType_MATCH) {

            }
            else if (token->type == Wave_TokenType_FOR) {

            }
            else if (token->type == Wave_TokenType_LOOP) {

            }
            else if (token->type == Wave_TokenType_SELF) { // mk: `self.x = 2 + self.y;`

            }
            else if (
                token->type == Wave_TokenType_BOOL_FALSE ||
                token->type == Wave_TokenType_BOOL_TRUE
                ) {

            }
            else switch (token->type) { // mk: handle all types in expr
            case Wave_TokenType_TY_BOOL:
            case Wave_TokenType_TY_I8:
            case Wave_TokenType_TY_I16:
            case Wave_TokenType_TY_I32:
            case Wave_TokenType_TY_I64:
                //case Wave_TokenType_TY_I128:
            case Wave_TokenType_TY_U8:
            case Wave_TokenType_TY_U16:
            case Wave_TokenType_TY_U32:
            case Wave_TokenType_TY_U64:
                //case Wave_TokenType_TY_U128:
            case Wave_TokenType_TY_F32:
            case Wave_TokenType_TY_F64:
            case Wave_TokenType_TY_V0:
            case Wave_TokenType_TY_STRING:
            case Wave_TokenType_TYPE:
                break;
            default:
                // mk: error
                break;
            }
        }
        else {
            // mk: error
        }


        const struct Wave_Token* const next = Wave_ParseScanner_peek(scanner);

        if (next->type == Wave_TokenType_EOF ||
            next->type == Wave_TokenType_EOX ||
            next->type == Wave_TokenType_COMMA ||
            next->type == Wave_TokenType_RPAREN ||
            next->type == Wave_TokenType_RBRACK ||
            next->type == Wave_TokenType_RBRACE ||
            next->type == Wave_TokenType_SEMICOLON
            ) { // mk: mark the end of the expression
            if (!is_last_token_not_an_operator &&
                last_token_type != Wave_TokenType_RANGE
                ) { // mk: error: expressions cannot end with a trailing operator
                PARSER_LOG(
                    Wave_LogType_Error,
                    Wave_LogSignalType_UnexpectedToken,
                    Wave_String_from(params.context, "expression cannot end with a trailing operator")
                );
                return result;
            }
            break;
        }

        is_last_token_not_an_operator = token->category != Wave_TokenCat_Operator;
        last_token_type = token->type;
    }

    return result;
}

/*

mk: this should be an example on how this works

- - - b + - a * 2 / 4;

1: [- -] - b + - a * 2 / 4;
2: [[- -] -] b + - a * 2 / 4;
3: [[[- -] -] b] + - a * 2 / 4;
4: [[[- -] -] b] + [- a] * 2 / 4;
5: [[[- -] -] b] + [[- a] (*) 2] / 4;
6: [[[- -] -] b] + [[[- a] * 2] (/) 4];
7: [[[[- -] -] b] (+) [[[- a] * 2] / 4]];

// transform?

// merges create temporaries (t), unary/binary create nodes (n)

0 1 2 3 4 5 6 7 8 9 10
- - - b + - a * 2 / 4;
1: [+] - b + - a * 2 / 4;		    [0   , 1] MERGE => (+ , t[0])
2: [-] b + - a * 2 / 4;			    [t[0], 2] MERGE => (- , t[1])
3: [-b] + - a * 2 / 4;			    [t[1], 3] UNARY => (-b, n[0])
4: [-b] + [-a] * 2 / 4;			    [n[0], 4, ?] BNARY => (   rr   )────────────────┐ (binding power is less than the next op)
4: [-b] + [-a] * 2 / 4;			    [5   , 6] UNARY => (-a, n[1])		            │
5: [-b] + [[-a] (*) 2] / 4;		    [n[1], 7, 8] BNARY => (-2a, n[2])		        │
6: [-b] + [[[-a] (*) 2] (/) 4];		[n[2], 9,10] BNARY => (-2a/4, n[3])	            │
7: [[-b] (+) [[[-a] (*) 2] (/) 4]];	[n[0], 4,n[3]] BINARY => (-b+(-2a/4), n[4])←────┘
*/
