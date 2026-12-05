#ifndef TOOL_OUTPUT_UTF8_H
#define TOOL_OUTPUT_UTF8_H

#include "tool-registry.h"

// Safety net for tool execution results: normalizes output, error and any
// text blocks of a structured content array to valid UTF-8 via
// enc::utf8_ensure (valid UTF-8 passes through byte-identical; CP866/CP1251
// console or file bytes become readable; anything else degrades to U+FFFD).
// Applied before the result reaches the display, the session file or the next
// model request, so a raw non-UTF-8 byte can never brick the conversation
// with nlohmann type_error.316. See encoding-detect.h for the contract.
void tool_result_ensure_utf8(tool_result & result);

#endif // TOOL_OUTPUT_UTF8_H
