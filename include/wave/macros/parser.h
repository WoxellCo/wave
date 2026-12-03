#ifndef WAVE_MACROS_PARSER_H
#define WAVE_MACROS_PARSER_H

#define PARSER_LOG(log_type, signal_type, message_string) \
    if (!Wave_LogVector_push( \
        params.context, \
        params.messages, \
        &(struct Wave_Log){ \
            .type = (log_type), \
            .signal.type = (signal_type), \
            .message = (message_string) \
        } \
    )) { \
        result.flags |= Wave_Parser_LOG_ERROR; \
    }

#define SUBPARSER_PUSH_OR_CRITICAL(onode, branch_node, or_else_message) \
    if (!Wave_Ast_push_branch( \
        params.context, \
        (onode), \
        (branch_node)\
    )) { \
        result.flags |= Wave_Parser_CRITICAL_ERROR; \
        PARSER_LOG( \
            Wave_LogType_Error, \
            Wave_LogSignalType_InvalidAllocation, \
            Wave_String_from(params.context, (or_else_message)) \
        ); \
        return result; \
    }

#define PARSER_PUSH_OR_CRITICAL(branch_node, or_else_message) \
    SUBPARSER_PUSH_OR_CRITICAL(&result.node, (branch_node), (or_else_message))

#define PARSER_INIT \
    struct Wave_ParseResult result = Wave_ParseResult_null; \
    const struct Wave_ParseScanner scanner = { \
        .context = params.context, \
        .vector = params.vector, \
        .vector_indexing_offset = vector_indexing_offset, \
        .shift = &result.consumed_token_count \
    };

#define SUBPARSER_INIT \
    struct Wave_SubparseResult result = Wave_SubparseResult_null; \
    const struct Wave_ParseScanner scanner = { \
        .context = params.context, \
        .vector = params.vector, \
        .vector_indexing_offset = vector_indexing_offset, \
        .shift = &result.consumed_token_count \
    };

#define PARSER_RES_FLAG_PROPAG(parse_result) \
    result.flags |= (parse_result).flags; \
    if (result.flags & Wave_Parser_CRITICAL_ERROR) { \
        return result; \
    } \
    if (result.flags & Wave_Parser_INTERRUPT) { \
        return result; \
    }

#endif
