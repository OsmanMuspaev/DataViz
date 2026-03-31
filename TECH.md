# DataViz Bridge — техническая документация

## Архитектура
- **DataVizServer** (cpp-httplib)
  - Раздаёт статику из `web/` (можно переопределить переменной `DATAVIZ_WEBROOT`).
  - GET `/api/chart?channel=NAME` — последний график, 204 если нет данных.
  - POST `/api/input` — опциональный callback `InputHandler` (необязательно).
  - Хранит последнюю картинку на канал в памяти.
  - Поток: `start_background()`, остановка `stop()` или деструктор.

- **Plot**
  - Собирает структуру Plotly (`traces`, `layout`, `meta`) и публикует в `DataVizServer`.
  - Методы `line`, `scatter`, `set_title`, `set_dynamic`, `clear`, `show`.
  - `show(true)` пробует открыть новое окно Chrome (google-chrome / open -na "Google Chrome" / start chrome).

- **Frontend (web/)**
  - Plotly из CDN, опрашивает `/api/chart` по каналу (по умолчанию `main`).
  - Кнопка «Панель» открывает настройки канала и интервала, закрывается по клику вне панели; график растянут на всю высоту окна.

## API (синтаксис)
### DataVizServer
```cpp
namespace dataviz {
class DataVizServer {
public:
    explicit DataVizServer(int port = 8080, std::string webroot = "web");
    ~DataVizServer();

    using InputHandler = std::function<std::optional<std::string>(const std::string& body,
                                                                   const std::string& channel)>;
    void set_input_handler(InputHandler cb);

    void update_chart(const std::string& chart_json, const std::string& channel);

    bool start_background();
    void stop();
    int port() const;
};
}
```

### Plot
```cpp
namespace dataviz {
class Plot {
public:
    Plot(std::string channel, DataVizServer& server);

    Plot& set_title(const std::string& title);
    Plot& set_dynamic(bool dynamic, int interval_ms = 2000);
    Plot& clear();

    Plot& line(const std::vector<double>& x,
               const std::vector<double>& y,
               const std::string& name,
               std::optional<std::string> color = std::nullopt);

    Plot& scatter(const std::vector<double>& x,
                  const std::vector<double>& y,
                  const std::string& name,
                  std::optional<std::string> color = std::nullopt,
                  int size = 8);

    void show(bool open = false);
};
}
```

### JSON, который уходит на фронт
```json
{
  "traces": [ { /* plotly trace */ } ],
  "layout": { "title": "...", "uirevision": "..." },
  "meta": {
    "updated_at": 1710000000,
    "poll_ms": 2000,
    "dynamic": true,
    "type": "2d",
    "uirevision": "chan-main"
  }
}
```
`Plot::show()` сам проставляет meta/layout.uirevision.

## CMake (минимум)
```cmake
add_library(dataviz STATIC src/dataviz.cpp src/plot.cpp)
target_include_directories(dataviz PUBLIC ${CMAKE_CURRENT_LIST_DIR}/include)
target_link_libraries(dataviz PRIVATE pthread)
```

## Правила интеграции
- Один `DataVizServer` на процесс, `start_background()` перед публикацией.
- Для каждого графика — `Plot("channel", server)`. По умолчанию фронт слушает `main`.
- Для стриминга вызывайте `show(false)` сколько нужно; `uirevision` сохранит зум.
- Для нескольких графиков — разные каналы, разные вкладки `/?channel=...`.

## Ограничения
- Нет auth; CORS = `*`.
- Нет персистентности — только последняя версия на канал в памяти.
- Нет готовых 3D/анимаций — можно класть свои Plotly traces вручную в `traces/layout` перед `show()`.

## Зависимости
- C++17, pthread, nlohmann::json (header-only), cpp-httplib (header-only).
- Клиент: Chrome (желательно в PATH) + Plotly CDN.
