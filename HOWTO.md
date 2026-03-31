# DataViz Bridge — как пользоваться в коде (шпаргалка)

## 1. Сервер
```cpp
#include "dataviz.hpp"
using namespace dataviz;

DataVizServer server(8080, "web");  // порт и путь к фронту
server.start_background();           // запустить HTTP сервер в фоне
// ... работа ...
server.stop();                       // опционально, деструктор тоже остановит
```
- `set_input_handler(cb)`: если нужен приём POST /api/input (чаще не нужен).
- `update_chart(json, channel)`: публиковать готовый Plotly JSON (обычно не нужно, делает Plot).

## 2. Построение графика
```cpp
#include "plot.hpp"
using namespace dataviz;

Plot plt("main", server);            // канал "main" — фронт его слушает по умолчанию
plt.set_title("Мой график");
plt.set_dynamic(true, 1000);          // подсказка фронту: опрашивать каждые 1000 мс (не обязательно)

plt.line(x, y, "Кривая");            // линия
plt.scatter(xp, yp, "Точки");        // маркеры

plt.show(true);                       // публикует в сервер и пробует открыть новое окно Chrome
```
- `clear()` — начать новую фигуру.
- `line` / `scatter` возвращают `Plot&`, можно чейнить: `plt.line(...).scatter(...);`
- Канал задаётся в конструкторе. Хотите другой — смените строку и откройте `/?channel=имя`.

## 3. Запуск и просмотр
1) Соберите/запустите свою программу с библиотекой.
2) Браузер откроется сам (если Chrome в PATH) или зайдите вручную: `http://localhost:8080/?channel=main`.
3) На странице кнопка «Панель» открывает настройки канала/интервала; график растянут на весь экран.

## 4. Минимальный CMake
```cmake
add_library(dataviz STATIC src/dataviz.cpp src/plot.cpp)
target_include_directories(dataviz PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
target_link_libraries(dataviz PRIVATE pthread)
```

## 5. Каналы
- Один сервер — много каналов. В `Plot("имя", server)` задайте канал.
- Фронт по умолчанию опрашивает `main`; смените канал в URL `?channel=NAME` или в панели.

## 6. Зависимости
- C++17, pthread, cpp-httplib (заголовочный), nlohmann::json (заголовочный).
- Клиент: Plotly CDN, Chrome (для `show(true)`).

## 7. Частые кейсы
- **Стриминг**: периодически обновляйте данные и вызывайте `show(false)` — фронт сохранит зум (uirevision ставится автоматически).
- **Несколько графиков**: используйте разные каналы, открывайте разные вкладки `/?channel=...`.
- **Без открытия окна**: вызывайте `show(false)`.
