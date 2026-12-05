# Анализ проблемы «кракозябр» в llama-agent (Windows, ru-RU)

**Дата:** 2026-11-04  
**Сборка:** llama-agent c11d528af (cross-mingw, static)  
**Среда:** Windows 10/11 x64, локаль ru-RU (OEM CP866, ANSI CP1251)

---

## 1. Суть проблемы

Агент запускает дочерние процессы (`cmd.exe`, `powershell.exe`) через `CreateProcess` + pipe и читает stdout как **сырые байты**, передавая их LLM без конвертации кодировки. В результате:

- `cmd.exe` пишет в pipe в **OEM-кодировке** (CP866 для ru-RU)
- `PowerShell` пишет в pipe в **UTF-8** (по умолчанию на Win10+)
- Агент трактует **всё как UTF-8** → кракозябры

---

## 2. Три типа кракозябр (обнаружены на практике)

### Тип 1: CP866 → прочитано как UTF-8

**Источник:** встроенные команды `cmd.exe` (dir, fsutil, net use, ipconfig, arp, sc query)

| Команда | Ожидаемый вывод | Фактический (кракозябры) |
|---------|----------------|--------------------------|
| `fsutil fsinfo drives` | `Диски: C:\` | `��᪨: C:\` |
| `net use` | `Сетевые подключения не используются.` | `����� ������祭�� ����� ���������.` |
| `net use` (2-я строка) | `Команда выполнена успешно.` | `� ᯨ᪥ ��� ������⮢.` |

**Файлы:** `drives.txt`, `drives3.txt` (рабочая директория агента)

### Тип 2: UTF-8 → прочитано как CP866

**Источник:** PowerShell (`netsh`, `Get-NetAdapter`, `Get-DnsClient`)

| Ожидаемый вывод | Фактический |
|----------------|-------------|
| `Настройка интерфейса "Ethernet 4"` | `╨Э╨░╤Б╤В╤А╨╛╨╣╨║╨░ ╨╕╨╜╤В╨╡╤А╤Д╨╡╨╣╤Б╨░` |
| `Инд     Мет         MTU          Состояние` | `╨Ш╨╜╨┤     ╨Ь╨╡╤В         MTU          ╨б╨╛╤Б╤В╨╛╤П╨╜╨╕╨╡` |
| `DNS-серверы с настройкой через DHCP:` | `DNS-╤Б╨╡╤А╨▓╨╡╤А╤Л ╤Б ╨╜╨░╤Б╤В╤А╨╛╤П╨║╨╛╨╣` |

**Файлы:** `audit2/net3.txt` (строки 119–158)

### Тип 3: UTF-8 → двойное кодирование через CP1251

**Источник:** лог-файлы Rust/Java-приложений (UTF-8 без BOM), читаемые агентом как CP1251

| Ожидаемый вывод | Фактический |
|----------------|-------------|
| `Запрошенное имя верно, но данные запрошенного типа не найдены.` | `Р—Р°РїСЂРѕС€РµРЅРЅРѕРµ РёРјСЏ...` |

**Файлы:** `audit2/net1.txt` (строки 41, 61, 67, 83, 96–108, 131–143)

---

## 3. Где в коде агента происходит ошибка

```
┌─────────────────────────────────────────────────────────┐
│  bash tool (src/tools/bash.cpp или аналог)              │
│                                                         │
│  CreateProcess("cmd /c ...")                            │
│       │                                                 │
│       ▼                                                 │
│  ReadFile(hReadPipe, buf, ...)  ← СЫРЫЕ БАЙТЫ          │
│       │                                                 │
│       ▼                                                 │
│  return std::string(buf)  ← БЕЗ КОНВЕРТАЦИИ ← БУГ!    │
│       │                                                 │
│       ▼                                                 │
│  [отправка в LLM context]                               │
└─────────────────────────────────────────────────────────┘
```

Аналогично для `read` tool: файл читается как байты → передаётся как есть.

---

## 4. Рекомендации по исправлению

### R1 (критично): Конвертация OEM → UTF-8 для cmd.exe

```cpp
// src/encoding.cpp
std::string oem_to_utf8(const std::string& raw) {
    int wlen = MultiByteToWideChar(CP_OEMCP, 0, raw.c_str(), (int)raw.size(), nullptr, 0);
    if (wlen <= 0) return raw;
    std::wstring wbuf(wlen, 0);
    MultiByteToWideChar(CP_OEMCP, 0, raw.c_str(), (int)raw.size(), wbuf.data(), wlen);
    int ulen = WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), wlen, nullptr, 0, nullptr, nullptr);
    std::string ubuf(ulen, 0);
    WideCharToMultiByte(CP_UTF8, 0, wbuf.data(), wlen, ubuf.data(), ulen, nullptr, nullptr);
    return ubuf;
}
```

### R2 (критично): Автоопределение UTF-8 (для PowerShell)

```cpp
bool is_valid_utf8(const std::string& s) {
    // Строгое декодирование: если MB_ERR_INVALID_CHARS не сработал → это UTF-8
    return MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS,
                               s.c_str(), (int)s.size(), nullptr, 0) > 0;
}
```

### R3 (высокий): Исправить read tool — BOM + автоопределение

```cpp
// 1. UTF-8 BOM (EF BB BF) → убрать BOM, читать как UTF-8
// 2. UTF-16 BOM (FF FE / FE FF) → конвертировать в UTF-8
// 3. Без BOM: try UTF-8 strict → if fail → try CP1251 → if fail → CP_OEMCP
```

### R4 (средний): Обёртка chcp 65001 (временный workaround)

```bat
:: agent.bat — временный workaround до исправления кода
chcp 65001 >nul
llama-agent.exe ...
```

### R5 (средний): Unit-тесты кодировок

Тест-кейсы для `test-encoding.cpp`:
1. Байты CP866 «Привет» → UTF-8 «Привет»
2. UTF-8 «Настройка» → не перекодировать
3. Файл с UTF-8 BOM → снять BOM, пропустить
4. Файл CP1251 → определить и конвертировать
5. Чистый ASCII → без изменений

### R6 (низкий): Документация

Добавить в README раздел «Кодировки» и в `agent.bat` комментарий.

---

## 5. Дерево принятия решений (псевдокод)

```
if (output_from_cmd_exe) {
    if (is_valid_utf8(raw))  return raw;       // chcp 65001 уже выставлен
    else                     return oem_to_utf8(raw);  // OEM → UTF-8
}
else if (output_from_powershell) {
    return raw;  // PowerShell уже UTF-8
}
else if (reading_file) {
    if (has_bom)             return strip_bom_and_decode();
    if (is_valid_utf8(raw))  return raw;
    return ansi_to_utf8(raw);  // CP1251 fallback
}
```

---

## 6. Затронутые команды (частичный список)

| Команда | Тип кракозябр |
|---------|---------------|
| `dir` (с русскими именами) | Тип 1 |
| `fsutil fsinfo drives` | Тип 1 |
| `net use` | Тип 1 |
| `netsh interface ...` | Тип 2 |
| `ipconfig` | Тип 1/2 |
| `arp -a` | Тип 1 |
| `sc query` (описания служб) | Тип 1 |
| `systeminfo` | Тип 1 |
| `tasklist` (имена служб) | Тип 1 |
| `Get-NetAdapter` (PS) | Тип 2 |
| `Get-DnsClient` (PS) | Тип 2 |
| Лог-файлы Rust/Java | Тип 3 |

---

## 7. Временный workaround (без пересборки)

Запустить агента из консоли с UTF-8:

```bat
chcp 65001
agent_strata.bat
```

Это заставит `cmd.exe` выводить UTF-8, и агент перестанет ломать вывод cmd-команд. Но **не** решит проблему с чтением файлов (Тип 3).

---

## 8. Итог

| Приоритет | Действие | Сложность |
|-----------|----------|-----------|
| Критично | R1: `oem_to_utf8()` в pipe-reader | Низкая (~20 строк) |
| Критично | R2: `is_valid_utf8()` детект | Низкая (~10 строк) |
| Высокий | R3: BOM + encoding detect в read tool | Средняя (~50 строк) |
| Средний | R4: chcp workaround в bat | Тривиальная |
| Средний | R5: unit-тесты | Средняя |
| Низкий | R6: документация | Тривиальная |

Объём изменений: ~100 строк C++ + ~50 строк тестов. Не требует новых зависимостей — только WinAPI (`MultiByteToWideChar`, `WideCharToMultiByte`).
