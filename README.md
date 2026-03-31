# DataViz Bridge

Лёгкая обёртка, чтобы отправлять графики из C++ в браузер через Plotly.

## Что внутри
- `include/` — заголовки `dataviz.hpp`, `plot.hpp`.
- `src/` — реализация.
- `web/` — фронтенд с Plotly и панелью (кнопка «Панель», график на весь экран).
- `TECH.md` — архитектура и API.
- `HOWTO.md` — краткая шпаргалка по использованию в коде.

## Быстрый старт
```cmake
add_library(dataviz STATIC src/dataviz.cpp src/plot.cpp)
target_include_directories(dataviz PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
target_link_libraries(dataviz PRIVATE pthread)
```
```cpp
#include "dataviz.hpp"
#include "plot.hpp"
using namespace dataviz;

int main() {
  DataVizServer server(8080, "web");
  server.start_background();
  Plot plt("main", server);
  plt.line(x, y, "demo").show(true); // откроет новое окно Chrome, если доступен
}
```
Откройте `http://localhost:8080/?channel=main`.

## Каналы
- Публикуйте в нужный канал при создании `Plot("name", server)`.
- Фронт по умолчанию слушает `main`; смените в URL `?channel=NAME` или в панели.

## Требования
- C++17, pthread, cpp-httplib (header-only), nlohmann::json (header-only).
- Браузер: Chrome в PATH для `show(true)`; иначе откройте URL вручную.
