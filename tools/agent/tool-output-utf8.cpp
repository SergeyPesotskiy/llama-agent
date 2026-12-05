#include "tool-output-utf8.h"

#include "encoding-detect.h"

void tool_result_ensure_utf8(tool_result & result) {
    result.output = enc::utf8_ensure(result.output);
    result.error  = enc::utf8_ensure(result.error);

    if (result.content.is_array()) {
        for (auto & block : result.content) {
            if (block.is_object() && block.contains("text") && block["text"].is_string()) {
                block["text"] = enc::utf8_ensure(block["text"].get<std::string>());
            }
        }
    } else if (result.content.is_string()) {
        result.content = enc::utf8_ensure(result.content.get<std::string>());
    }
}
