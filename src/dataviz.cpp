#include "dataviz.hpp"

#include <chrono>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "httplib.h"

namespace dataviz {

DataVizServer::DataVizServer(int port, std::string webroot)
    : port_(port), webroot_(std::move(webroot)) {
    // Разрешаем переопределять webroot через переменную окружения.
    if (const char *env_root = std::getenv("DATAVIZ_WEBROOT")) {
        if (std::strlen(env_root) > 0) webroot_ = env_root;
    }
    namespace fs = std::filesystem;
    fs::path root_path = webroot_;

    auto try_path = [](const fs::path &p) -> std::optional<fs::path> {
        if (fs::exists(p) && fs::is_directory(p)) return p;
        return std::nullopt;
    };

    // Кандидаты путей
    if (!root_path.is_absolute()) root_path = fs::current_path() / root_path;
    std::optional<fs::path> found = try_path(root_path);

    if (!found) found = try_path(fs::current_path() / "web");
    if (!found) found = try_path(fs::current_path().parent_path() / "web"); // when running from build/

    if (found) {
        webroot_ = found->string();
    } else {
        webroot_ = root_path.string(); // keep something; will 404 but error will be printed later
    }
}

DataVizServer::~DataVizServer() { stop(); }

void DataVizServer::set_input_handler(InputHandler cb) { handler_ = std::move(cb); }

void DataVizServer::update_chart(const std::string &chart_json, const std::string &channel) {
    std::lock_guard<std::mutex> lock(chart_mutex_);
    charts_by_channel_[channel] = chart_json;
}

bool DataVizServer::start_background() {
    if (running_) return false;
    running_ = true;
    server_ = std::make_unique<httplib::Server>();

    // Статические файлы (фронтенд)
    bool mounted = server_->set_mount_point("/", webroot_);
    std::cerr << "Serving static files from: " << webroot_ << (mounted ? "" : " (mount failed)") << "\n";

    // Отдаём index по корню
    server_->Get("/", [this](const auto &, auto &res) {
        std::filesystem::path index = std::filesystem::path(webroot_) / "index.html";
        std::ifstream in(index, std::ios::binary);
        if (!in) {
            res.status = 404;
            res.set_content("index.html not found", "text/plain");
            return;
        }
        std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        res.set_content(content, "text/html");
    });

    // CORS для удобства локальной разработки
    auto add_cors = [](httplib::Response &res) {
        res.set_header("Access-Control-Allow-Origin", "*");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    };

    server_->Options("/.*", [add_cors](const auto &, auto &res) {
        add_cors(res);
        res.status = 200;
    });

    auto channel_for = [](const httplib::Request &req) -> std::string {
        auto val = req.get_param_value("channel");
        return val.empty() ? "main" : val;
    };

    server_->Get("/api/chart", [this, add_cors, channel_for](const auto &req, auto &res) {
        add_cors(res);
        std::lock_guard<std::mutex> lock(chart_mutex_);
        auto it = charts_by_channel_.find(channel_for(req));
        if (it == charts_by_channel_.end()) {
            res.status = 204; // No Content
            return;
        }
        res.set_content(it->second, "application/json");
    });

    server_->Post("/api/input", [this, add_cors, channel_for](const auto &req, auto &res) {
        add_cors(res);
        if (!handler_) {
            res.status = 501;
            res.set_content("{\"error\":\"no handler registered\"}", "application/json");
            return;
        }
        auto channel = channel_for(req);
        auto maybe_chart = handler_(req.body, channel);
        if (maybe_chart) {
            update_chart(*maybe_chart, channel);
            res.set_content(*maybe_chart, "application/json");
        } else {
            res.set_content("{}", "application/json");
        }
    });

    thread_ = std::thread([this]() { run(); });
    return true;
}

void DataVizServer::run() {
    if (!server_) return;
    if (!server_->listen("0.0.0.0", port_)) {
        std::cerr << "DataVizServer: failed to bind port " << port_
                  << " (" << std::strerror(errno) << ")\n";
    }
    running_ = false;
}

void DataVizServer::stop() {
    if (!running_) return;
    if (server_) {
        server_->stop();
    }
    if (thread_.joinable()) {
        thread_.join();
    }
    running_ = false;
}

} // namespace dataviz
