#include "sdk.h"
#include <boost/asio/io_context.hpp>
#include <boost/asio/signal_set.hpp>
#include <boost/log/utility/setup/console.hpp>
#include <boost/archive/text_iarchive.hpp>
#include <iostream>
#include <thread>
#include <boost/program_options.hpp>
#include <string>
#include <vector>
#include <optional>
#include <fstream>
#include <memory>
#include <cstdlib>

#include "json_loader.h"
#include "request_handler.h"
#include "loot_generator.h"
#include "model_serialization.h"
#include "connection_pool.h"
#include "service_pstgre.h"


using namespace std::literals;
namespace net = boost::asio;
namespace sys = boost::system;
namespace http = boost::beast::http;
using pqxx::operator"" _zv;

namespace {

// Запускает функцию fn на n потоках, включая текущий
template <typename Fn>
void RunWorkers(unsigned n, const Fn& fn) {
    n = std::max(1u, n);
    std::vector<std::jthread> workers;
    workers.reserve(n - 1);
    // Запускаем n-1 рабочих потоков, выполняющих функцию fn
    while (--n) {
        workers.emplace_back(fn);
    }
    fn();
}


}  // namespace

constexpr const char DB_URL_ENV_NAME[]{ "GAME_DB_URL" };

struct AppConfig {
    std::string db_url;
};

AppConfig GetConfigFromEnv() {
    AppConfig config;
    if (const auto* url = std::getenv(DB_URL_ENV_NAME)) {
        config.db_url = url;
    }
    else {
        throw std::runtime_error(DB_URL_ENV_NAME + " environment variable not found"s);
    }
    return config;
}

struct Arg {
    std::string config =""s;
    std::string static_catalog = ""s;
    int tick=0;
    bool random_spawn_points=false;
    bool set_tick = false;
    std::string state_file = ""s;
    int state_period = 0;
    bool set_state_period = false;
};

void InitDataBase(connection_pool::ConnectionPool& connection_pool) {
    auto connect = connection_pool.GetConnection();
    pqxx::work work{ *connect };

    auto query_text = R"sql(CREATE TABLE IF NOT EXISTS retired_players(
    id UUID PRIMARY KEY,
    name varchar(100) NOT NULL,
    score integer CHECK(score>=0) NOT NULL,
    play_time_ms integer CHECK(play_time_ms>0) NOT NULL);
    )sql"_zv;
    auto query_index = R"sql(
        CREATE INDEX IF NOT EXISTS idx_retired_players_score_time_name
        ON retired_players(score DESC, play_time_ms ASC, name ASC);
        )sql"_zv;
    work.exec(query_text);
    work.exec(query_index);
    work.commit();
}


[[nodiscard]] std::optional<Arg> ParseCommandLine(int argc, const char* const argv[]) {
    namespace po = boost::program_options;
    po::options_description desc{ "Allowed options"s };
    Arg args;
    desc.add_options()
        // Добавляем опцию --help и её короткую версию -h
        ("help,h", "produce help message")
        ("tick-period,t", po::value(&args.tick)->value_name("milliseconds"s), "set tick period")
        ("config-file,c", po::value(&args.config)->value_name("file"s), "set config file path")
        ("www-root,w", po::value(&args.static_catalog)->value_name("dir"s), "set static files root")
        ("randomize-spawn-points", "spawn dogs at random positions")
        ("state-file,s", po::value(&args.state_file)->value_name("state"), "set state file path")
        ("save-state-period,p", po::value(&args.state_period)->value_name("milliseconds"s), "set state period");

    po::variables_map vm;
    po::store(po::parse_command_line(argc, argv, desc), vm);
    po::notify(vm);
    if(vm.contains("help"s)) {
        // Если был указан параметр --help, то выводим справку и возвращаем nullopt
        std::cout << desc;
        return std::nullopt;
    }
    if (vm.contains("tick-period"s)) {
        args.set_tick = true;
    }
    if (!vm.contains("config-file"s)) {
        throw std::runtime_error("None config-file"s);
    }
    if (!vm.contains("www-root"s)) {
        throw std::runtime_error("None root static"s);
    }
    if (vm.contains("randomize-spawn-points"s)) {
        args.random_spawn_points = true;
    }
    if (vm.contains("save-state-period"s)) {
        args.set_state_period = true;
    }
    if (!vm.contains("state-file"s)) {
        args.set_state_period = false;
    }
    return args;
}

void GameState(const std::filesystem::path& state_path, model::Game& game) {
    std::ifstream input(state_path);
    if (!input) {
        return;
    }
        serialization::GameState game_state;
        boost::archive::text_iarchive ia{ input };
        ia >> game_state;
        game_state.Restore(game);
}

int main(int argc, const char* argv[]) {
    std::string res_run_workers = "";
    int code = 0;
    std::optional<Arg> args;
    try {
        args = ParseCommandLine(argc, argv);
        if (args == std::nullopt) {
            return 0;
        }
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    try {
        boost::log::add_console_log(
            std::cout,
            keywords::auto_flush = true
        );



        // 1. Загружаем карту из файла и построить модель игры
        model::Game game;
        tropheies::TropheiesOnTheMaps trophei_on_the_maps;
        loot_gen::LootGenerator loot_gen=json_loader::LoadGame(args.value().config, game, trophei_on_the_maps);

        game.SetRandomStatePoint(args.value().random_spawn_points);

        if (!args.value().state_file.empty()) {
            GameState(args.value().state_file, game);
        }


        std::shared_ptr<serialization::SerializationListener> serializetion_listener = args.value().state_file.empty() ? nullptr 
            : std::make_shared< serialization::SerializationListener>(args.value().state_file);

        if (args.value().set_state_period && !args.value().state_file.empty()) {
            serializetion_listener->SetTimePeriodSave(static_cast<std::chrono::milliseconds>(args.value().set_state_period));
        }

        auto ser_res = args.value().set_state_period && !args.value().state_file.empty() ? serializetion_listener : nullptr;

        const unsigned num_threads = std::thread::hardware_concurrency();

        AppConfig app_config = GetConfigFromEnv();
        connection_pool::ConnectionPool connection_pool{ 1, [app_config] {
                                     auto conn = std::make_shared<pqxx::connection>(app_config.db_url);
                                     conn->prepare("select_one", "SELECT 1;");
                                     return conn;
        }
        };
        InitDataBase(connection_pool);
        servise::DataBaseServise data_base_service(connection_pool);

        http_handler::Application application{ game, loot_gen, trophei_on_the_maps, ser_res, data_base_service };

        // 2. Инициализируем io_context
        
        net::io_context ioc(num_threads);
        auto api_strand = net::make_strand(ioc);

        // 3. Добавляем асинхронный обработчик сигналов SIGINT и SIGTERM

        net::signal_set signals(ioc, SIGINT, SIGTERM);
        signals.async_wait([&ioc](const sys::error_code& ec, [[maybe_unused]] int signal_number) {
            if (!ec) {
                BOOST_LOG_TRIVIAL(info) << json_loader::GetLogError(http_handler::GetTimeLogCurrently(), static_cast<int>(ec.value()),
                    ec.message(), "accept");
                ioc.stop();
            }
            });


        // 4. Создаём обработчик HTTP-запросов и связываем его с моделью игры
        std::optional <int> tick_parametr=std::nullopt;
        if (args.value().set_tick) {
            tick_parametr = args.value().tick;
        }
        http_handler::RequestHandler handler{application, args.value().static_catalog, api_strand, tick_parametr};

        // 5. Запустить обработчик HTTP-запросов, делегируя их обработчику запросов

        const auto address = net::ip::make_address("0.0.0.0");
        constexpr net::ip::port_type port = 8080;


        http_handler::LoggingRequestHandler handler_log{ handler , {address, port}};

        http_server::ServeHttp(ioc, { address, port }, [&handler_log](auto&& req, auto&& send) {
            handler_log(std::forward<decltype(req)>(req), std::forward<decltype(send)>(send));
            });
        BOOST_LOG_TRIVIAL(info) << json_loader::GetLogStartServer(http_handler::GetTimeLogCurrently(), static_cast<int>(port), address.to_string());

        // 6. Запускаем обработку асинхронных операций
            RunWorkers(std::max(1u, num_threads), [&ioc] {
                ioc.run();
                });
            serializetion_listener->SaveGame(game);
    }
    catch (const std::exception& ex) {
        res_run_workers = ex.what();
        code = EXIT_FAILURE;
    }
    BOOST_LOG_TRIVIAL(info) << json_loader::GetLogStopServer(http_handler::GetTimeLogCurrently(), code, res_run_workers);
    return code;
}
