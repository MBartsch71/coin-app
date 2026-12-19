#include <catch2/catch_test_macros.hpp>
#include <cpr/cpr.h>
#include "config/app_config.hpp"

#include <chrono>
#include <string>
#include <thread>
#include <pqxx/pqxx>

#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace {

        // RAII guard: start the real app binary as a subprocess,
        // kills and reaps it when the test ends - pass or fail
        class AppProcess {
            public:
                AppProcess(const char* wrapper, const char* env_file, const char* binary) {
                    pid_ = fork();
                    if (pid_ == 0) {
                        execl(wrapper, wrapper, env_file, binary,
                              static_cast<char*>(nullptr));
                        _exit(127);
                    }
                }

                ~AppProcess() {
                    if (pid_ > 0) {
                        kill(pid_, SIGTERM);
                        waitpid(pid_, nullptr, 0);
                    }
                }

                AppProcess(const AppProcess&) = delete;
                AppProcess& operator=(const AppProcess&) = delete;

            private:
                pid_t pid_ = -1;
        };

        bool wait_until_ready(const std::string& base_url) {
            for (int attempt = 0; attempt < 50; ++attempt) {
                auto response = cpr::Get(cpr::Url{base_url + "/health"},
                                         cpr::Timeout{std::chrono::milliseconds{200}});
                if (response.status_code == 200) {
                    return true;
                }
                std::this_thread::sleep_for(std::chrono::milliseconds{100});
            }
            return false;   
        }
} // namespace

TEST_CASE("E2E: health endpoint answers", "[e2e]") {
    auto config = config::EnvironmentLoader::load();
    const std::string base_url =
        "http://127.0.0.1:" + std::to_string(config.web_port);

    AppProcess app{COINAPP_ENV_WRAPPER, COINAPP_TEST_ENV, COINAPP_BINARY};
    REQUIRE(wait_until_ready(base_url));

    auto response = cpr::Get(cpr::Url{base_url + "/health"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text == "OK");
}

TEST_CASE("E2E: api returns the collections as JSON", "[e2e]") {
    auto config = config::EnvironmentLoader::load();
    const std::string base_url =
        "http://127.0.0.1:" + std::to_string(config.web_port);
    const std::string conn_str = static_cast<std::string>(config);

        // Seed: one collection in the mdisposable test databse
    { 
        pqxx::connection conn{conn_str};
        pqxx::work tx{conn};
        tx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
        tx.exec("INSERT INTO collections (name, owner) "
                "VALUES ('TEST_Gold', 'TEST_Matthias')");
        tx.commit();
    }

    AppProcess app{COINAPP_ENV_WRAPPER, COINAPP_TEST_ENV, COINAPP_BINARY};
    REQUIRE(wait_until_ready(base_url));

    auto response = cpr::Get(cpr::Url{base_url + "/api/collections"});
    REQUIRE(response.status_code == 200);
    CHECK(response.text.find("TEST_Gold") != std::string::npos);
    CHECK(response.text.find("TEST_Matthias") != std::string::npos);

    // Cleanup
    {
        pqxx::connection conn{conn_str};
        pqxx::work tx{conn};
        tx.exec("DELETE FROM collections WHERE name LIKE 'TEST_%'");
        tx.commit();
    }
}