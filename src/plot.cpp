#include "plot.hpp"

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <random>
#include <sstream>

#include "dataviz.hpp"

using nlohmann::json;

namespace dataviz {

Plot::Plot(std::string channel, DataVizServer &server)
    : channel_(std::move(channel)), server_(server) {
    clear();
}

Plot &Plot::set_title(const std::string &title) {
    doc_["layout"]["title"] = title;
    return *this;
}

Plot &Plot::set_dynamic(bool dynamic, int interval_ms) {
    dynamic_ = dynamic;
    interval_ms_ = interval_ms;
    ensure_meta();
    return *this;
}

Plot &Plot::clear() {
    doc_ = json::object();
    doc_["traces"] = json::array();
    doc_["layout"] = {
        {"title", "Plot"},
        {"template", "plotly_white"}
    };
    ensure_meta();
    return *this;
}

Plot &Plot::line(const std::vector<double> &x, const std::vector<double> &y,
                 const std::string &name, std::optional<std::string> color) {
    json trace{
        {"x", x},
        {"y", y},
        {"mode", "lines"},
        {"name", name},
        {"line", {{"color", color.value_or(random_color())}, {"width", 3}}}
    };
    doc_["traces"].push_back(trace);
    return *this;
}

Plot &Plot::scatter(const std::vector<double> &x, const std::vector<double> &y,
                    const std::string &name, std::optional<std::string> color, int size) {
    json trace{
        {"x", x},
        {"y", y},
        {"mode", "markers"},
        {"name", name},
        {"marker", {{"color", color.value_or(random_color())}, {"size", size}}}
    };
    doc_["traces"].push_back(trace);
    return *this;
}

void Plot::show(bool open) {
    ensure_meta();
    server_.update_chart(doc_.dump(), channel_);
    if (open) {
        std::ostringstream url;
        url << "http://localhost:" << server_.port() << "/?channel=" << channel_;
        open_browser(url.str());
    }
}

void Plot::ensure_meta() {
    doc_["meta"]["type"] = "2d";
    doc_["meta"]["updated_at"] = std::chrono::system_clock::to_time_t(std::chrono::system_clock::now());
    doc_["meta"]["dynamic"] = dynamic_;
    doc_["meta"]["poll_ms"] = interval_ms_;
}

std::string Plot::random_color() {
    static thread_local std::mt19937 rng{std::random_device{}()};
    std::uniform_int_distribution<int> dist(0, 255);
    std::ostringstream ss;
    ss << "#" << std::hex << std::setw(2) << std::setfill('0') << dist(rng)
       << std::setw(2) << std::setfill('0') << dist(rng)
       << std::setw(2) << std::setfill('0') << dist(rng);
    return ss.str();
}

void Plot::open_browser(const std::string &url) {
// Стартуем в отдельном окне Google Chrome, если он доступен.
#if defined(__APPLE__)
    std::string cmd = "open -na \"Google Chrome\" --args --new-window \"" + url + "\"";
#elif defined(_WIN32)
    // Потребует chrome в PATH; иначе вернётся к системному open ниже.
    std::string cmd = "start \"\" chrome --new-window \"" + url + "\"";
#else
    std::string cmd = "google-chrome --new-window \"" + url + "\"";
#endif
    // если chrome недоступен, пробуем системный open
    std::system(cmd.c_str());
}

} // namespace dataviz
