# Аттестация снимка wrp1979/llama-agent (подтверждение подлинности эталона)

Дата проверки: 2026-12-05.

- Форк: https://github.com/wrp1979/llama-agent, единственный бранч `master`,
  снимок `13c9652af` (14.01.2026, после PR #16 и до миграции 8f62d2bd,
  которую автор форка тоже подтянул).
- Каталог `tools/agent/subagent/` этого снимка скачан и сравнён побайтово
  (md5) с эталоном `8f62d2bd` из удалённого fullstackwebdev/llama-agent
  (объекты хранятся у нас, см. ../SOURCE.md):
  ВСЕ 8 ФАЙЛОВ СОВПАЛИ побайтово. То есть снимок wrp1979 — независимое
  подтверждение, что файлы в этой ветке (= эталон) не претерпели правок.

- md5 (совпадают у fullstackwebdev@8f62d2bd и wrp1979@13c9652af):
```
bee7b2289e1e636ad9bdf1a2ba231ece  subagent-display.cpp
ca0c0842045acb7e8a54d5bb1a03121e  subagent-display.h
74430ae05c20e1e5daa9179bf165401b  subagent-output.cpp
e2deb55fe97908c28d9771b841ae82f3  subagent-output.h
325551b660a9ec2ea8a3dade29887c8b  subagent-runner.cpp
fd860f758e80c50aa92008a6658bca39  subagent-runner.h
8c653e6687a8d807ab10dd7e80d3667c  subagent-types.cpp
65d4e30d4aabe7a879d40f4a348642e3  subagent-types.h
```

## Собственный вклад форка wrp1979 («запас на будущее», к субагенту не относится)
- Docker/CUDA-обвязка llama-agent и llama-agent-server (multi-stage, compose,
  порт 8081, LLAMA_HTTPLIB);
- scripts/sync-llama-cpp.sh — скрипт синхронизации с апстримом;
- SvelteKit веб-UI к llama-agent-server: чат, автогенерация заголовков сессий
  через LLM, API управления моделями (единственная сторонняя надстройка UI
  в этой экосистеме; база январская — при интересе портировать вручную).

Репозиторий wrp1979 жив на GitHub; риск исчезновения — у fullstackwebdev
(уже исчез), поэтому эталон и бандл зафиксированы у нас.
