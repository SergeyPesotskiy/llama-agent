# Эталон оригинала субагентов fullstackwebdev (запас на будущее)

Дата сохранения: 2026-12-05.

## Провенанс (цепочка подлинности)
- Оригинальный автор фичи «subagents / task tool»: PR #10, #11, #16 в
  https://github.com/fullstackwebdev/llama-agent :
    3a3a1813  2026-01-08  feat(agent): add subagent support with task tool          (PR #10)
    e6f31926  2026-01-08  agent: add thread-safe parallel subagent support          (PR #11)
    84e0c377  2026-01-13  agent: make subagents opt-in via --subagents flag         (PR #16)
    8f62d2bd  2026-02-09  agent: migrate task posting to cli_prompt/chat_parser_params
              (последняя версия оригинала; файлы из неё лежат в этом каталоге)
- Реепозиторий fullstackwebdev/llama-agent УДАЛЁН с GitHub (проверено 05.12.2026).
  Объекты коммитов сохранены у нас: /home/user/llama-agent-ti2-kit/source
  (refs: refs/reference/subagent-origin -> 8f62d2bd) и в бандле
  /home/user/git/fullstackwebdev-subagent-origin.bundle.
- Независимая копия того же состояния найдена в форке
  https://github.com/wrp1979/llama-agent @ 13c9652af (снимок 2026-01-14 +
  миграция 8f62d2bd): все 8 файлов побайтово совпали с 8f62d2bd (md5).
- В master gary149/llama-agent эта реализация жила до синка 01.10 (в нашей базе
  6f0c44294 каталога tools/agent/subagent уже нет), поэтому фичу портировали
  заново (наш c13612130 и далее).

## Соотношение с нашим портом (проверено diff/md5 2026-12-05)
- 5 из 8 файлов нашего порта побайтово равны оригиналу
  (subagent-display.*, subagent-output.*, subagent-types.h);
- runner.cpp (+109/-11), runner.h (-9/+8), types.cpp (+17/-3) — только наши
  дополнения: async-разрешения, абстракция inference_backend, mingw-фиксы
  (dir/findstr/where в read-only фильтре), фиксы функциональных тестов.
  Ничего из оригинала не потеряно.

## Зачем это здесь
- если мейнтейнер gary149 попросит в PR #44 «чистый оригинал без наших фиксов»
  или upstream-спорт уйдёт дальше — берём отсюда;
- эталон для сравнения при рефакторинге субагентов (параллельный режим из
  PR #11 у нас сознательно не включён — см. pr-4 budgets-parallel).

Ветка-эталон в нашем форке: reference/subagent-original (орфан, не мержить).
Лицензия: MIT (llama.cpp), авторство — fullstackwebdev.

## Дополнение от 05.12.2026 (в этой же ветке)
- `patches/` — оригинальные PR #10/#11/#16 и миграция в виде format-patch
  (применяются к базе их эпохи);
- `wrp1979-notes.md` — аттестация независимого снимка + список собственного
  вклада wrp1979 (Docker/UI) как «запас на будущее»;
- полная история оригинала (подлинные коммиты): бандл
  fullstackwebdev-subagent-origin.bundle — лежит в /home/user/git/ (на .148)
  и приложен ассетом к GitHub-релизу `subagent-origin-8f62d2bd` нашего форка
  (прямой push ref невозможен: PAT без workflow-scope).
