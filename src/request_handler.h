 #pragma once
#include "sdk.h"
#include "http_server.h"
#include <boost/beast/http.hpp>
#include <filesystem>
#include "model.h"
#include "json_loader.h"
#include <string_view>
#include <string>
#include <variant>
#include <memory>
#include <unordered_map>
#include <utility>
#include <boost/log/trivial.hpp>     // для BOOST_LOG_TRIVIAL
#include <boost/log/core.hpp>        // для logging::core
#include <boost/log/expressions.hpp> // для выражения, задающего фильтр 
#include <boost/log/utility/setup/file.hpp>
#include <boost/log/utility/setup/common_attributes.hpp>
#include <boost/date_time.hpp>
#include <boost/log/utility/manipulators/add_value.hpp>
#include <boost/json.hpp>
#include <chrono>
#include <optional>
#include "ticker.h"
#include "loot_generator.h"
#include "model_serialization.h"
#include "service_pstgre.h"


namespace logging = boost::log;
namespace keywords = boost::log::keywords;
namespace sinks = boost::log::sinks;


BOOST_LOG_ATTRIBUTE_KEYWORD(additional_data, "AdditionalData", boost::json::value)
BOOST_LOG_ATTRIBUTE_KEYWORD(timestamp, "timestamp", boost::posix_time::ptime)


namespace http_handler {
namespace beast = boost::beast;
namespace http = beast::http;
using namespace std::literals;
namespace sys = boost::system;
namespace net = boost::asio;
using tcp = net::ip::tcp;
using namespace std::literals;
const static int MAX_ITEMS_RECORD = 100;


std::string DecodeURL(std::string_view target);

bool CheckCommandMove(const std::string& command_move);

std::optional < model::DirectionInSpace> GetDirectionInSpace(const std::string & command_move);

struct ContentType {
    ContentType() = delete;
    static std::string_view GetContentType(std::string expansion);
    constexpr static std::string_view TEXT_HTML = "text/html"sv;
    constexpr static std::string_view TEXT_CSS = "text/css"sv;
    constexpr static std::string_view TEXT_TXT = "text/plain"sv;
    constexpr static std::string_view TEXT_JS = "text/javascript"sv;
    constexpr static std::string_view APP_JSON = "application/json"sv;
    constexpr static std::string_view APP_XML = "application/xml"sv;
    constexpr static std::string_view IMG_PNG = "image/png"sv;
    constexpr static std::string_view IMG_JPEG = "image/jpeg"sv;
    constexpr static std::string_view IMG_GIF = "image/gif"sv;
    constexpr static std::string_view IMG_BMP = "image/bmp"sv;
    constexpr static std::string_view IMG_ICO = "image/vnd.microsoft.icon"sv;
    constexpr static std::string_view IMG_TIFF = "image/tiff"sv;
    constexpr static std::string_view IMG_SVG = "image/svg+xml"sv;
    constexpr static std::string_view AUDIO_MP3 = "audio/mpeg"sv;
    constexpr static std::string_view UNKNOWN = "application/octet-stream"sv;
};

struct EndPointHandler {
    constexpr static std::string_view LIST_MAPS = "/api/v1/maps"sv;
    constexpr static std::string_view MAP = "/api/v1/maps/"sv;
    constexpr static std::string_view JOIN  = "/api/v1/game/join"sv;
    constexpr static std::string_view PLAYERS = "/api/v1/game/players"sv;
    constexpr static std::string_view STATE = "/api/v1/game/state"sv;
    constexpr static std::string_view ACTIONS = "/api/v1/game/player/action"sv;
    constexpr static std::string_view TICK = "/api/v1/game/tick"sv;
    constexpr static std::string_view RECORD = "/api/v1/game/records";

};

struct ErrorType {
    constexpr static std::pair<std::string_view, std::string_view> METHOD_NOT_ALLOWED = { "invalidMethod"sv, "Invalid method"sv };
    constexpr static std::pair<std::string_view, std::string_view> BAD_REQUEST = { "badRequest"sv, "Bad request"sv };
    constexpr static std::pair<std::string_view, std::string_view> INVALID_ARGUMENT_PARSE = { "invalidArgument"sv, "Request parse error"sv };
    constexpr static std::pair<std::string_view, std::string_view> NOT_FOUND_MAP = { "mapNotFound"sv, "Map not found"sv };
    constexpr static std::pair<std::string_view, std::string_view> INVALID_NAME_DOG = { "invalidArgument"sv, "Invalid name"sv };
    constexpr static std::pair<std::string_view, std::string_view> INVALID_TOKEN = { "invalidToken"sv, "Authorization header is missing"sv };
    constexpr static std::pair<std::string_view, std::string_view> UNKNOWN_TOKEN = { "unknownToken"sv, "Player token has not been found"sv };
};

const std::string GetTimeLogCurrently();

class Application {
public:
    using Maps = model::Game::Maps;
    using IdMap = model::Map::Id;
    using DogId = model::Dog::Id;
    using DogPtr = std::shared_ptr<model::Dog>;
    using SpeedDog = model::SpeedDog;
    using Token = model::Token;
    using ListSerPtr = std::shared_ptr<serialization::SerializationListener>;

    Application(model::Game& game, loot_gen::LootGenerator & loot_gener, tropheies::TropheiesOnTheMaps& trophei_on_the_maps, ListSerPtr list_ptr, servise::DataBaseServise &data_base)
        :game_(game)
    , loot_gen_(loot_gener)
    , trophei_on_maps_(trophei_on_the_maps)
    , serialization_listener_(list_ptr)
    , data_base_(data_base){
    }

    const Maps& GetMaps() const {
        return game_.GetMaps();
    }

    const model::Map* FindMap(const IdMap& id) const {
        return game_.FindMap(id);
    }

    const model::Player& AddPlayerInGame(const std::string& name_dog, IdMap id_map, int count_trophei_on_the_map) {
        return game_.AddPlayerInGame(name_dog, id_map, count_trophei_on_the_map);
    }

    const std::unordered_map <DogId, DogPtr, model::DogIdHasher>& GetListPlayers(const model::Token& token) const;

    const std::unordered_map<model::Trophei::Id, model::TropheiPtr, model::TropheiIdHasher>& GetListTropheiOnTheMap(const model::Token& token)const;

    std::pair<const DogId, const model::Token> GetIdAndTokenPlayer(const model::Player* player) const;

    const model::SpeedDog GetSpeedDog(const DogPtr dog)const {
        return dog->GetSpeedDog();
    }

    const model::CoordDog GetCootdDog(const DogPtr dog)const {
        return dog->GetCoordDog();
    }

    const model::DirectionInSpace GetDirectionInSpace(const DogPtr dog)const {
        return  dog->GetDirectionInSpace();
    }

    bool SetSpeedDog(const Token& token, std::optional<model::DirectionInSpace> direction_space);

    void GameTick(std::chrono::milliseconds time);

    const std::vector<tropheies::Trophei>& GetListTropheiInTheMap(const IdMap & map_id)const {
        return trophei_on_maps_.GetListTropheiInTheMap(map_id);
    }
    size_t GetCountTropheiesOnTeMap(const IdMap & map_id)const {
        return trophei_on_maps_.GetCountTropheiesOnTeMap(map_id);
    }
    
    std::vector<player_domain::InfoPlayer> GetRecordPlayers(size_t start_index, size_t record_count);

    bool CheckDeletePlayer(const model::Token& token)const {
        return game_.CheckDeletePlayerGame(token);
    }

private:
    model::Game& game_;
    loot_gen::LootGenerator & loot_gen_;
    tropheies::TropheiesOnTheMaps& trophei_on_maps_;
    ListSerPtr serialization_listener_;
    servise::DataBaseServise& data_base_;
    SpeedDog SetDirectionSpeed(model::DirectionInSpace direction, model::RealDimension speed)const;
    void CheckStopPlayers(const std::vector<model::InfoRemovePlayer>& list_player);
};

class RequestHandlerAPI : public std::enable_shared_from_this<RequestHandlerAPI> {
public:
    using Strand = net::strand<net::io_context::executor_type>;
    // Запрос, тело которого представлено в виде строки
    using StringRequest = http::request<http::string_body>;
    // Ответ, тело которого представлено в виде строки
    using StringResponse = http::response<http::string_body>;

    using DogId = model::Dog::Id;
    using DogPtr = std::shared_ptr<model::Dog>;
    using ListPlayersGame = const std::unordered_map <DogId, DogPtr, model::DogIdHasher>;

    explicit RequestHandlerAPI(Application &app, Strand api_strand, std::optional<int> tick)
        : api_strand_(api_strand)
        , app_(app)
        , tick_(tick){
    }

    void Start();

    RequestHandlerAPI(const RequestHandlerAPI&) = delete;
    RequestHandlerAPI& operator=(const RequestHandlerAPI&) = delete;

    template <typename Body, typename Allocator, typename Send>
    void operator()(http::request<Body, http::basic_fields<Allocator>>&& req, Send&& send) {
        auto version = req.version();
        auto keep_alive = req.keep_alive();
        auto target = DecodeURL(req.target());
        auto method = req.method();
        std::string body = req.body();
        std::string token_input = std::string(req[http::field::authorization]);
        if (!token_input.empty()) {
            token_input = json_loader::ParseInputTokenPlayer(token_input);
        }
        try {
            auto handle = [self = shared_from_this(), send,
                req = std::forward<decltype(req)>(req),
                version, keep_alive, target, method, body, token_input] {
                try {
                    if (target.starts_with(EndPointHandler::LIST_MAPS)) {
                        send(self->GetResponceMap(target, method, version, keep_alive));
                        return;
                    }
                    else if (target == EndPointHandler::JOIN) {
                        send(self->GetResponceJoin(method, version, keep_alive, body));
                        return;
                    }
                    else if (target == EndPointHandler::PLAYERS) {
                        send(self->GetResponcePlayers(method, version, keep_alive, body, token_input));
                        return;
                    }
                    else if (target == EndPointHandler::STATE) {
                        send(self->GetResponceStatePlayer(method, version, keep_alive, token_input));
                        return;
                    }
                    else if (target == EndPointHandler::ACTIONS) {
                        send(self->GetResponceAction(method, version, keep_alive, token_input, body));
                        return;
                    }
                    else if (target == EndPointHandler::TICK) {
                        if (self->tick_ != std::nullopt) {
                        send(self->ReportError(http::status::bad_request, version, keep_alive, method, ErrorType::BAD_REQUEST));
                        }
                        else {
                        send(self->GetResponseTick(method, version, keep_alive, token_input, body));
                        }
                        return;
                    }
                    else if (target.starts_with(EndPointHandler::RECORD)) {
                        send(self->GetResponseRecord(method, version, keep_alive, target));
                    }
                    else {
                        send(self->ReportError(http::status::bad_request, version, keep_alive, method, ErrorType::BAD_REQUEST));
                        return;
                    }
                }
                catch (...) {
                        send(self->ReportError(http::status::bad_request, version, keep_alive, method, ErrorType::INVALID_ARGUMENT_PARSE));
                        return;
                }
                };
                return net::dispatch(api_strand_, handle);
        }
        catch (...) {
           send(ReportError(http::status::bad_request, version, keep_alive, method, ErrorType::BAD_REQUEST));
        }
    }

private:
    StringResponse MakeStringResponse(http::status status, std::string_view body, unsigned http_version, bool keep_alive, http::verb method, 
        std::string_view content_type=ContentType::APP_JSON, std::string_view allow = ""sv)const;
    StringResponse GetResponceMap(std::string_view target, http::verb method, unsigned http_version, bool keep_alive)const;
    StringResponse HandleAPIRequestPlayer(http::verb method, unsigned http_version, bool keep_alive, const model::Player * player)const;
    StringResponse HandleAPIRequestPlayersList(http::verb method, unsigned http_version, bool keep_alive, 
        const  ListPlayersGame &players_list)const;
    StringResponse GetResponceStatePlayer(http::verb method, unsigned http_version, bool keep_alive
        ,const std::string& token_input)const;
    StringResponse ReportError(http::status status,unsigned http_version, bool keep_alive, http::verb method, std::pair<std::string_view, 
                std::string_view> error,std::string_view allow = ""sv)const;
    StringResponse GetResponceJoin(http::verb method, unsigned http_version, bool keep_alive, const std::string &body)const;
    StringResponse GetResponcePlayers(http::verb method, unsigned http_version, bool keep_alive, const std::string& body,const std::string &token_input)const;
    std::optional<StringResponse> ChekAutorizationDataPlayer(http::verb method, unsigned http_version, bool keep_alive,
    const std::string& token_input)const;
    StringResponse GetResponceAction(http::verb method, unsigned http_version, bool keep_alive
        , const std::string& token_input, const std::string & body)const;
    std::optional<StringResponse> CheckMethodInputRequestGet(http::verb method, unsigned http_version, bool keep_alive)const;
    std::optional<StringResponse> CheckMethodInputRequestPost(http::verb method, unsigned http_version, bool keep_alive)const;
    StringResponse GetResponseTick(http::verb method, unsigned http_version, bool keep_alive
        , const std::string& token_input, const std::string& body)const;
    StringResponse GetResponseRecord(http::verb method, unsigned http_version, bool keep_alive, const std::string& target)const;

    Strand api_strand_;
    Application& app_;
    std::optional<int> tick_;
    std::shared_ptr<ticker::Ticker> ticker_;
};

class RequestHandler {
public:
    // Запрос, тело которого представлено в виде строки
    using StringRequest = http::request<http::string_body>;
    // Ответ, тело которого представлено в виде строки
    using StringResponse = http::response<http::string_body>;

    using Strand = net::strand<net::io_context::executor_type>;

    explicit RequestHandler(Application &app, const std::filesystem::path& path, Strand api_strand, std::optional<int> tick)
        : app_(app)
        , base_path_{ std::filesystem::weakly_canonical(path) } 
        , request_api_{std::make_shared<RequestHandlerAPI>(app_, api_strand, tick)}{
        request_api_->Start();
    }

    RequestHandler(const RequestHandler&) = delete;
    RequestHandler& operator=(const RequestHandler&) = delete;

    template <typename Body, typename Allocator, typename Send>
    void operator()(http::request<Body, http::basic_fields<Allocator>>&& req, Send&& send) {
        const auto text_response = [this, &req](http::status status, std::string_view text, std::string_view content_type = ContentType::APP_JSON) {
            return MakeStringResponse(status, text, req.version(), req.keep_alive(), content_type);
            };

            if (req.target().starts_with("/api/")) {
                request_api_->operator()(std::move(req), send);
                return;
            }
                std::string target_request = DecodeURL(req.target());
                std::filesystem::path path;
                std::string content_type;
                GetContentTypeAndPath(target_request, content_type, path);
                if (!IsSubPath(path, base_path_)) {
                    send(text_response(http::status::bad_request, "Bad request"sv, ContentType::TEXT_HTML));
                    return;
                }
                http::response <http::file_body> res;
                res.version(11);  // HTTP/1.1
                res.result(http::status::ok);
                res.insert(http::field::content_type, content_type);
                http::file_body::value_type file;
                if (sys::error_code ec; file.open(path.string().c_str(), beast::file_mode::read, ec), ec) {
                    send(text_response(http::status::not_found, "404 Not Found"sv, ContentType::TEXT_TXT));
                    return;
                }
                res.body() = std::move(file);
                res.prepare_payload();
                send(res);
                return;
    }

private:
    bool IsSubPath(std::filesystem::path path, std::filesystem::path base);
    StringResponse MakeStringResponse(http::status status, std::string_view body, unsigned http_version,bool keep_alive,  std::string_view content_type);
    void GetContentTypeAndPath(const std::string& target, std::string& content_type, std::filesystem::path & path);

    std::filesystem::path base_path_;
    Application &app_;
    const std::string_view START_PAGE_FILE = "index.html"sv;
    std::shared_ptr <RequestHandlerAPI> request_api_;
};

template<class SomeRequestHandler>
class LoggingRequestHandler {
    template <typename Request>
    void LogRequest(const Request& r)const {
        auto time = GetTimeLogCurrently();
        auto ip_address = endpoint_.address().to_string();
        auto URI = std::string(r.target());
        auto method = std::string(boost::beast::http::to_string(r.method()));
        BOOST_LOG_TRIVIAL(info) << json_loader::GetLogRequestTime(time, ip_address, URI, method);
    }

    template <typename Response>
    void LogResponse(const Response& r, const std::chrono::steady_clock::time_point start_time)const {
        auto end_time = std::chrono::steady_clock::now();
        auto response_time = static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(end_time - start_time).count());
        auto time = GetTimeLogCurrently();
        auto ip_address = endpoint_.address().to_string();
        auto code = static_cast<int>(r.result_int());
        std::string content_type = "null";
        if (r.find(http::field::content_type) != r.end()) {
            content_type = std::string(r[http::field::content_type]);
        }
        BOOST_LOG_TRIVIAL(info) << json_loader::GetLogResponse(time, ip_address, response_time, code, content_type);
    }

public:
    using Strand = net::strand<net::io_context::executor_type>;

    LoggingRequestHandler(SomeRequestHandler& handler, const tcp::endpoint& endpoint) 
        :decorated_(handler)
        , endpoint_(endpoint){
    }

    template <typename Body, typename Allocator, typename Send>
    void operator () (http::request<Body, http::basic_fields<Allocator>>&& req, Send&& send) {
        LogRequest(req);
        auto start_time = std::chrono::steady_clock::now();
        auto logging_send = [send, start_time, this](auto&& resp)  {
            LogResponse(resp, start_time);
            send(resp);
            };
        decorated_(std::forward<decltype(req)>(req), logging_send);
    }

private:
    SomeRequestHandler& decorated_;
    const tcp::endpoint& endpoint_;
};

}
// namespace http_handler
