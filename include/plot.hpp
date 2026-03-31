#pragma once

#include <optional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "dataviz.hpp"

namespace dataviz {

// Минимальный помощник для построения графиков в стиле Plotly.
class Plot {
public:
    Plot(std::string channel, DataVizServer &server);

    // Оформление
    Plot &set_title(const std::string &title);
    Plot &set_dynamic(bool dynamic, int interval_ms = 2000);
    Plot &clear();

    // Данные
    Plot &line(const std::vector<double> &x, const std::vector<double> &y,
               const std::string &name = "line",
               std::optional<std::string> color = std::nullopt);
    Plot &scatter(const std::vector<double> &x, const std::vector<double> &y,
                  const std::string &name = "points",
                  std::optional<std::string> color = std::nullopt, int size = 8);

    // Отправить в UI; при желании открыть браузер.
    void show(bool open_browser = true);

private:
    std::string channel_;
    DataVizServer &server_;
    nlohmann::json doc_;
    bool dynamic_{false};
    int interval_ms_{2000};

    void ensure_meta();
    static std::string random_color();
    static void open_browser(const std::string &url);
};

} // namespace dataviz
