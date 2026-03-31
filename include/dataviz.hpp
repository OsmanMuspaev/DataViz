#pragma once

#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>

namespace httplib { class Server; }

namespace dataviz {

// Лёгкий HTTP‑мост между C++ приложением и встроенным web‑UI.
class DataVizServer {
public:
    using InputHandler = std::function<std::optional<std::string>(const std::string &payload,
                                                                  const std::string &channel)>;

    DataVizServer(int port = 8080, std::string webroot = "web");
    ~DataVizServer();

    // Установить callback, который получает сырые JSON из UI (POST /api/input).
    void set_input_handler(InputHandler cb);

    // Обновить JSON графика, который отдаётся UI (GET /api/chart).
    // Формат — тот, который понимает фронт; по умолчанию это Plotly traces.
    void update_chart(const std::string &chart_json, const std::string &channel = "main");

    // Запустить HTTP‑сервер в отдельном потоке. Вернёт false, если уже запущен.
    bool start_background();

    // Остановить сервер и присоединить поток, если запущен.
    void stop();

    bool is_running() const { return running_; }
    int port() const { return port_; }

private:
    void run();

    int port_;
    std::string webroot_;
    InputHandler handler_;

    std::unique_ptr<httplib::Server> server_;
    std::thread thread_;
    std::atomic<bool> running_{false};

    std::mutex chart_mutex_;
    std::unordered_map<std::string, std::string> charts_by_channel_;
};

} // namespace dataviz
