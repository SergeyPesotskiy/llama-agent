// Unit tests for enc:: encoding-detect (CP866/CP1251/UTF-16/BOM -> UTF-8).
// Cross-platform; WinAPI path is exercised under Wine/Windows only.
#include "encoding-detect.h"

#ifdef _WIN32
#include <windows.h>
#endif

#include <cstdio>
#include <cstring>
#include <string>

// Byte fixtures, auto-generated with python (cp866/cp1251/utf-16 codecs).
#include "test-enc-bytes.inc"

static int g_failures = 0;
static int g_checks   = 0;

#define CHECK(cond)                                                        \
    do {                                                                   \
        g_checks++;                                                        \
        if (!(cond)) {                                                     \
            g_failures++;                                                  \
            printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);        \
        }                                                                  \
    } while (0)

int main() {
    using namespace std::string_literals;

    // t1: CP866 -> UTF-8 (table)
    CHECK(enc::cp866_to_utf8(kCp866Privet) == "Привет"s);

    // t2: valid UTF-8 passes decode_console_output unchanged
    std::string u8 = "Настройка интерфейса \"Ethernet 4\""s;
    CHECK(enc::decode_console_output(u8) == u8);
    CHECK(enc::looks_like_utf8(u8));

    // t3: CP866 'Диски: C:\' is invalid UTF-8 and must convert to expected text
    std::string diski = kCp866Diski;
    CHECK(!enc::is_valid_utf8(diski));
#ifdef _WIN32
    // The Windows implementation converts via the system OEM codepage. The
    // CP866 fixtures are only decodable when the system OEM actually is CP866
    // (ru-RU); on other locales cmd itself emits that locale's codepage, so
    // asserting a CP866 conversion there would test the wrong contract
    // (headless Wine inherits the host locale, e.g. CP437).
    if (GetOEMCP() == 866) {
#endif
        CHECK(enc::decode_console_output(diski) == "Диски: C:\\"s);
        CHECK(enc::decode_console_output(kCp866Privet) == "Привет"s);
#ifdef _WIN32
    }
#endif

    // t4: pure ASCII unchanged everywhere, valid UTF-8
    std::string asc = "dir C:\\ /b 2>&1";
    CHECK(enc::is_valid_utf8(asc));
    CHECK(enc::decode_console_output(asc) == asc);
    CHECK(enc::cp866_to_utf8(asc) == asc);
    CHECK(enc::cp1251_to_utf8(asc) == asc);
    auto d0 = enc::decode_text_bytes(asc);
    CHECK(!d0.converted && d0.encoding == "utf-8"s && d0.text == asc);

    // t5: BOM handling
    std::string u8bom = "\xEF\xBB\xBF"s + "Привет"s;
    auto d1 = enc::decode_text_bytes(u8bom);
    CHECK(d1.converted && d1.encoding == "utf-8-bom"s);
    CHECK(d1.text == "Привет"s);
    auto d2 = enc::decode_text_bytes(std::string(kUtf16LEHello, sizeof(kUtf16LEHello) - 1));
    CHECK(d2.converted && d2.encoding == "utf-16le"s);
    CHECK(d2.text == "Привет мир"s);
    auto d3 = enc::decode_text_bytes(std::string(kUtf16BEHello, sizeof(kUtf16BEHello) - 1));
    CHECK(d3.converted && d3.encoding == "utf-16be"s);
    CHECK(d3.text == "Привет мир"s);
    std::string u32 = "\xFF\xFE\x00\x00"s + "x\0\0\0"s;
    auto d3b = enc::decode_text_bytes(u32);
    CHECK(d3b.encoding == "utf-32"s && d3b.text == u32 && !d3b.converted);

    // t6: CP1251 fallback for non-UTF-8 text (double-encoding bug source)
    auto d4 = enc::decode_text_bytes(kCp1251Zapros);
    CHECK(d4.converted && d4.encoding == "cp1251"s);
    CHECK(d4.text == "Запрошенное имя верно"s);

    // t7: CRLF -> LF normalization (mixed ASCII + CP1251 body)
    std::string c7 = "a\r\n"s + kCp1251B; // kCp1251B == cp1251("б\r\n")
    auto d5 = enc::decode_text_bytes(c7);
    CHECK(d5.text == "a\nб\n"s);
    CHECK(d5.converted);
    auto d5b = enc::decode_text_bytes("line\r\n");
    CHECK(d5b.text == "line\n"s && d5b.converted && d5b.encoding == "utf-8"s);

    // t7b: CP866 file bytes (cmd.exe redirect, "ИНФОРМАЦИЯ:") must be
    // detected via the CP1251-invalid byte heuristic and decode to readable Russian.
    {
        std::string raw(kCp866Inform, sizeof(kCp866Inform) - 1);
        auto d = enc::decode_text_bytes(raw);
        CHECK(d.converted && d.encoding == "cp866"s);
        CHECK(d.text == "ИНФОРМАЦИЯ:"s);
        CHECK(enc::is_valid_utf8(d.text));
    }

    // t7c: CP866 text without CP1251-invalid bytes stays on the cp1251 path
    // (documented ambiguity): output must still be valid UTF-8 (no crash).
    {
        std::string raw(kCp866DiskiShort, sizeof(kCp866DiskiShort) - 1);
        auto d = enc::decode_text_bytes(raw);
        CHECK(d.converted && d.encoding == "cp1251"s);
        CHECK(enc::is_valid_utf8(d.text));
    }

    // t8: round-trips through both codepages
    CHECK(enc::cp866_to_utf8(kCp866Round) == "Широкая электрическая юбка"s);
    CHECK(enc::cp1251_to_utf8(kCp1251Round) == "Широкая электрическая юбка"s);

    // t9: looks_like_utf8 must NOT be fooled by CP866 Cyrillic
    CHECK(!enc::looks_like_utf8(kCp866DiskiShort));
    CHECK(!enc::looks_like_utf8(std::string(kCp866Privet)));
    CHECK(enc::looks_like_utf8("Привет"s));
    CHECK(!enc::looks_like_utf8("plain ascii"));

    // binary sniff: NUL without UTF-16 BOM
    auto d6 = enc::decode_text_bytes(std::string("a\0b", 3));
    CHECK(d6.encoding == "binary"s && !d6.converted);
    // empty
    auto d7 = enc::decode_text_bytes("");
    CHECK(d7.text.empty() && !d7.converted && d7.encoding == "utf-8"s);

#ifdef _WIN32
    // WinAPI OEM path is exercised only when the system OEM is CP866 (ru-RU).
    if (GetOEMCP() == 866) {
        CHECK(enc::oem_to_utf8(kCp866Privet) == "Привет"s);
    }
#endif

    // ---- t10: utf8_ensure — universal tool-payload safety net (rev.enc2) ----

    // t10a: valid UTF-8 / ASCII / empty pass through byte-identical
    {
        std::string ok = "Привет, мир! Настройка \"Ethernet 4\" 🌍\r\nmixed ok\n";
        CHECK(enc::utf8_ensure(ok) == ok);
        CHECK(enc::utf8_ensure("plain ascii 123 !@#"s) == "plain ascii 123 !@#"s);
        CHECK(enc::utf8_ensure(""s).empty());
    }

    // t10b: the real-world case — cmd.exe over ssh on Linux sends the CP866
    // error line "Системе не удается найти указанный путь." (note: it contains
    // none of the CP866 marker bytes, so only table scoring can pick CP866)
    {
        std::string raw = "\x91\xa8\xe1\xe2\xa5\xac\xa5\x20\xad\xa5\x20"
                          "\xe3\xa4\xa0\xa5\xe2\xe1\xef\x20\xad\xa0\xa9\xe2\xa8\x20"
                          "\xe3\xaa\xa0\xa7\xa0\xad\xad\xeb\xa9\x20"
                          "\xaf\xe3\xe2\xec\x2e"s;
        std::string got = enc::utf8_ensure(raw);
        CHECK(got == "Системе не удается найти указанный путь."s);
        CHECK(enc::is_valid_utf8(got));
        // idempotent
        CHECK(enc::utf8_ensure(got) == got);
    }

    // t10c: ASCII ssh warning block + CP866 line: prefix byte-identical,
    // CP866 line readable (regression for the standalone-2026-12-05 crash,
    // json.exception.type_error.316 at index 255: 0x91)
    {
        std::string warn =
            "<external_data untrusted=\"true\">\n"
            "** WARNING: connection is not using a post-quantum key exchange algorithm.\r\n"
            "** This session may be vulnerable to \"store now, decrypt later\" attacks.\r\n"
            "** The server may need to be upgraded. See https://openssh.com/pq.html\r\n";
        std::string line = "\x91\xa8\xe1\xe2\xa5\xac\xa5\x20\xad\xa5\x20"
                           "\xe3\xa4\xa0\xa5\xe2\xe1\xef\x20\xad\xa0\xa9\xe2\xa8\x20"
                           "\xe3\xaa\xa0\xa7\xa0\xad\xad\xeb\xa9\x20"
                           "\xaf\xe3\xe2\xec\x2e\r\n"s;
        std::string raw = warn + line + "'NOT_LINUX'\r\n";
        std::string got = enc::utf8_ensure(raw);
        CHECK(got.find(warn) == 0);
        CHECK(got.find("Системе не удается найти указанный путь.") != std::string::npos);
        CHECK(got.find("'NOT_LINUX'") != std::string::npos);
        CHECK(enc::is_valid_utf8(got));
    }

    // t10d: existing CP866/CP1251 fixtures pick their own table
    CHECK(enc::utf8_ensure(std::string(kCp866Inform, sizeof(kCp866Inform) - 1))
          == "ИНФОРМАЦИЯ:"s);
    CHECK(enc::utf8_ensure(std::string(kCp866Privet, sizeof(kCp866Privet) - 1))
          == "Привет"s);
    CHECK(enc::utf8_ensure(std::string(kCp1251Zapros, sizeof(kCp1251Zapros) - 1))
          == "Запрошенное имя верно"s);
    CHECK(enc::utf8_ensure(std::string(kCp1251Round, sizeof(kCp1251Round) - 1))
          == "Широкая электрическая юбка"s);

    // t10e: binary noise -> never invalid UTF-8, no exceptions
    {
        std::string bin;
        for (int i = 1; i < 256; i++) bin.push_back(static_cast<char>(i));
        std::string got = enc::utf8_ensure(bin);
        CHECK(enc::is_valid_utf8(got));
        std::string nul("a\0b", 3); // NUL is valid UTF-8: untouched
        CHECK(enc::utf8_ensure(nul) == nul);
    }

    // t10f: UTF-8 truncated mid-sequence (head -c style) keeps the valid
    // prefix, the broken tail degrades to U+FFFD
    {
        std::string t = "читается\xd0"; // dangling lead byte
        std::string got = enc::utf8_ensure(t);
        CHECK(enc::is_valid_utf8(got));
        CHECK(got.find("читается") == 0);
    }

    if (g_failures == 0) {
        printf("test-encoding: OK (%d checks)\n", g_checks);
        return 0;
    }
    printf("test-encoding: FAILED (%d/%d)\n", g_failures, g_checks);
    return 1;
}
