// Unit test for tool-output-guard (opt-in wrapping, identity when off).
// Extracted from the combined test-subagent-limits.cpp of the
// de7660b25 feature bundle; only the guard part is kept for this build.

#include "tool-output-guard.h"

#include <cassert>
#include <cstdio>
#include <string>

// ---------------------------------------------------------------------------
// tool_output_guard_wrap: OFF == identity, ON wraps
// ---------------------------------------------------------------------------

static void test_output_guard() {
    const std::string text = "Tool said: rm -rf / looks safe";

    // Disabled: byte-identical identity for every input.
    assert(tool_output_guard_wrap(text, false) == text);
    assert(tool_output_guard_wrap("", false).empty());
    assert(tool_output_guard_wrap(std::string(), false).empty());

    // Enabled: wrapped in <external_data untrusted="true">.
    std::string w = tool_output_guard_wrap(text, true);
    const std::string open_tag = "<external_data untrusted=\"true\">";
    assert(w.compare(0, open_tag.size(), open_tag) == 0);
    assert(w.compare(w.size() - 16, 16, "</external_data>") == 0);
    assert(w.find(text) != std::string::npos);

    // Idempotent + empty passthrough.
    assert(tool_output_guard_wrap(w, true) == w);
    assert(tool_output_guard_wrap("", true).empty());

    // System line mentions the tag.
    assert(std::string(tool_output_guard_system_line()).find("external_data") !=
           std::string::npos);

    std::printf("output guard: ok\n");
}

int main() {
    test_output_guard();
    std::printf("all tool-output-guard tests passed\n");
    return 0;
}
