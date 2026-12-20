#ifndef COINAPP_TESTS_E2E_HELPERS_HPP
#define COINAPP_TESTS_E2E_HELPERS_HPP

#include <cpr/cpr.h>
#include <pqxx/pqxx>
#include "config/app_config.hpp"

#include <chrono>
#include <string>
#include <thread>

#include <signal.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

namespace e2e {

    // Test environment, derived once from the .env.test that the wrapper injects
    struct Context {
        std::string base_url;
        std::string connection_string;
        
        auto wait_until_ready() -> const bool {
            for (int attempt = 0; attempt < 50; ++attempt) {
                auto response = cpr::Get(cpr::Url{base_url + "/health"},
                                         cpr::Timeout{std::chrono::milliseconds{200}});
                if (response.status_code == 200)  return true;
                std::this_thread::sleep_for(std::chrono::milliseconds{100});
            }
            return false;   
        }

        void db_exec(const std::string& sql) const {
            pqxx::connection conn{connection_string};
            pqxx::work tx{conn};
            tx.exec(sql);
            tx.commit();
        }
    };

    inline auto make_context() -> Context {
        auto config = config::EnvironmentLoader::load();
        return Context{
            .base_url = "http://127.0.0.1:" + std::to_string(config.web_port),
            .connection_string = static_cast<std::string>(config),
        };
    }

    // RAII guard: starts the real app binary as a subprocess,
    // kills and reaps it when the tests ends - pass or fail
        class AppProcess {
            public:
                AppProcess() {
                    pid_ = fork();
                    if (pid_ == 0) {
                        execl(COINAPP_ENV_WRAPPER, COINAPP_ENV_WRAPPER,
                                COINAPP_TEST_ENV, COINAPP_BINARY,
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
        
} // namespace e2e

#endif // COINAPP_TESTS_E2E_HELPERS_HPP

