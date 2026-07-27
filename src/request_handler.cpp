#include "sdk.h"
#include "request_handler.h"
#include <filesystem>
#include <string>
#include <string_view>
#include <cctype>
#include <boost/log/utility/setup/console.hpp>
#include <iostream>
#include <memory>

using namespace std::literals;


namespace http_handler {

    char DecodeHex(char symb1, char symb2) {
        std::string hex = ""s;
        hex += symb1;
        hex += symb2;
        int value = std::stoi(hex, nullptr, 16);
        return static_cast<char>(value);
    }

    std::string DecodeURL(std::string_view target) {
        std::string result = ""s;

        for (size_t i = 0; i <= target.size() - 1;) {
            if (target[i] == '%' && i < target.size() - 2) {
                if (std::isxdigit(static_cast<char>(target[i + 1])) && std::isxdigit(static_cast<char>(target[i + 2]))) {
                    result += DecodeHex(target[i + 1], target[i + 2]);
                    i += 3;
                    continue;
                }
            }
            else if (target[i] == '+') {
                result += ' ';
                ++i;
                continue;
            }
            result += target[i];
            ++i;
        }

        return result;
    }

    std::string_view ContentType::GetContentType(std::string expansion) {
        if (expansion.empty()) {
            return UNKNOWN;
        }
        for (auto& c : expansion) {
            c = std::tolower(c);
        }
        if (expansion == "htm"sv || expansion == "html"sv) {
            return TEXT_HTML;
        }
        if (expansion == "css"sv) {
            return TEXT_CSS;
        }
        if (expansion == "txt"sv) {
            return TEXT_TXT;
        }
        if (expansion == "js"sv) {
            return TEXT_JS;
        }
        if (expansion == "json"sv) {
            return APP_JSON;
        }
        if (expansion == "xml"sv) {
            return APP_XML;
        }
        if (expansion == "png"sv) {
            return IMG_PNG;
        }
        if (expansion == "jpg" || expansion == "jpe" || expansion == "jpeg") {
            return IMG_JPEG;
        }
        if (expansion == "gif"sv) {
            return IMG_GIF;
        }
        if (expansion == "bmp"sv) {
            return IMG_BMP;
        }
        if (expansion == "ico"sv) {
            return IMG_ICO;
        }
        if (expansion == "tiff"sv || expansion == "tif"sv) {
            return IMG_TIFF;
        }
        if (expansion == "svg"sv || expansion == "svgz"sv) {
            return IMG_SVG;
        }
        if (expansion == "mp3"sv) {
            return AUDIO_MP3;
        }
        return UNKNOWN;
    }

    const std::string GetTimeLogCurrently() {
        auto ts = boost::posix_time::second_clock::local_time();
        return to_iso_extended_string(ts);
    }

    RequestHandlerAPI::StringResponse RequestHandlerAPI::GetResponceMap(std::string_view target, http::verb method,
        unsigned http_version, bool keep_alive)const {
        auto method_check = CheckMethodInputRequestGet(method, http_version, keep_alive);
        if (method_check != std::nullopt) {
            return method_check.value();
        }
        if (target == EndPointHandler::LIST_MAPS) {
            auto list_map = app_.GetMaps();
            return MakeStringResponse(http::status::ok, json_loader::GetListMaps(list_map), http_version, keep_alive, method);
        }
        else if (target.starts_with(EndPointHandler::MAP)) {
            std::string_view prefix = EndPointHandler::MAP;
            auto id_map = target.substr(prefix.size());
            model::Map::Id id{ std::string(id_map) };
            auto map = app_.FindMap(id);
            if (map == nullptr) {
                return MakeStringResponse(http::status::not_found, json_loader::GetAnswerMapNotFound(), http_version, keep_alive, method);
            }
                return MakeStringResponse(http::status::ok, json_loader::GetFullInfoMap(*map,app_.GetListTropheiInTheMap(id)), http_version, keep_alive, method);
        }
        return ReportError(http::status::bad_request, http_version, keep_alive, method, ErrorType::BAD_REQUEST);
    }

    RequestHandlerAPI::StringResponse RequestHandlerAPI::MakeStringResponse(http::status status, std::string_view body, unsigned http_version, bool keep_alive, http::verb method,
        std::string_view content_type, std::string_view allow)const {
        StringResponse response(status, http_version);
        response.set(http::field::content_type, content_type);
        if (method == http::verb::head) {
            response.body() = ""s;
            response.content_length(0);
        }
        else {
            response.body() = body;
            response.content_length(body.size());
        }
        response.keep_alive(keep_alive);
        response.set(http::field::cache_control, "no-cache");
        if (!allow.empty()) {
            response.set(http::field::allow, allow);
        }
        return response;
    }

    RequestHandlerAPI::StringResponse RequestHandlerAPI::ReportError(http::status status, unsigned http_version, bool keep_alive, http::verb method, 
        std::pair<std::string_view, std::string_view> error,std::string_view allow)const {
        return MakeStringResponse(status, json_loader::GetAnswerError(error.first, error.second),
            http_version, keep_alive, method, ContentType::APP_JSON,allow);
     }

   RequestHandlerAPI::StringResponse  RequestHandlerAPI::HandleAPIRequestPlayer(http::verb method, unsigned http_version, bool keep_alive, const model::Player* player)const {
       auto data_player = app_.GetIdAndTokenPlayer(player);
        return MakeStringResponse(http::status::ok, json_loader::GetDataForPlayer(*data_player.first, *data_player.second), http_version, keep_alive, method);
    }

   RequestHandlerAPI::StringResponse RequestHandlerAPI::HandleAPIRequestPlayersList(http::verb method, unsigned http_version, bool keep_alive, 
       const  ListPlayersGame& list_players)const{
        return MakeStringResponse(http::status::ok, json_loader::GetListPlayer(list_players), http_version, keep_alive, method);
    }

   void RequestHandler::GetContentTypeAndPath(const std::string& target_request, std::string& content_type, std::filesystem::path& path) {
        if (target_request.empty() || target_request == "/") {
            path = base_path_ / START_PAGE_FILE;
            content_type = ContentType::TEXT_HTML;
        }
        else {
            auto index = target_request.find_last_of('.');
            if (index == std::string::npos || index + 1 >= target_request.size()) {
                content_type = ContentType::UNKNOWN;
            }
            else {
                auto ext = target_request.substr(index + 1);
                content_type = ContentType::GetContentType(std::string(ext));
            }
            path = base_path_ / target_request.substr(1);
            path = std::filesystem::weakly_canonical(path);
        }
   }

   bool RequestHandler::IsSubPath(std::filesystem::path path, std::filesystem::path base) {
       // Приводим оба пути к каноничному виду (без . и ..)
       path = std::filesystem::weakly_canonical(path);
       base = std::filesystem::weakly_canonical(base);

       // Проверяем, что все компоненты base содержатся внутри path
       for (auto b = base.begin(), p = path.begin(); b != base.end(); ++b, ++p) {
           if (p == path.end() || *p != *b) {
               return false;
           }
       }
       return true;
   }

   RequestHandler::StringResponse RequestHandler::MakeStringResponse(http::status status, std::string_view body, unsigned http_version,
       bool keep_alive, std::string_view content_type) {
       StringResponse response(status, http_version);
       response.set(http::field::content_type, content_type);
       response.body() = body;
       response.content_length(body.size());
       response.keep_alive(keep_alive);
       return response;
   }

   RequestHandlerAPI::StringResponse RequestHandlerAPI::GetResponceJoin(http::verb method, unsigned http_version, bool keep_alive, 
       const std::string& body)const {
       auto method_check = CheckMethodInputRequestPost(method, http_version, keep_alive);
       if (method_check != std::nullopt) {
           return method_check.value();
       }
       std::string name_dog = ""s;
       std::string map_id = ""s;
       json_loader::ParseNameDogAndIdMap(name_dog, map_id, body);
       if (map_id.empty() || name_dog.empty()) {
           return ReportError(http::status::bad_request, http_version, keep_alive, method, ErrorType::INVALID_ARGUMENT_PARSE);
       }
       auto map = app_.FindMap(model::Map::Id{ map_id });
       if (map == nullptr) {
           return ReportError(http::status::not_found, http_version, keep_alive, method, ErrorType::NOT_FOUND_MAP);
       }
       auto player = app_.AddPlayerInGame(name_dog, model::Map::Id{ map_id },app_.GetCountTropheiesOnTeMap(model::Map::Id{ map_id }));
       return HandleAPIRequestPlayer(method, http_version, keep_alive, &player);
   }

   RequestHandlerAPI::StringResponse RequestHandlerAPI::GetResponcePlayers(http::verb method, unsigned http_version, bool keep_alive, 
       const std::string& body, const std::string& token_input)const {
       auto method_check = CheckMethodInputRequestGet(method, http_version, keep_alive);
       if (method_check != std::nullopt) {
           return method_check.value();
       }
       auto res = ChekAutorizationDataPlayer(method, http_version, keep_alive, token_input);
       if (res != std::nullopt) {
           return res.value();
       }
       auto list_players = app_.GetListPlayers(model::Token{ token_input });
       return HandleAPIRequestPlayersList(method, http_version, keep_alive, list_players);
   }

   RequestHandlerAPI::StringResponse RequestHandlerAPI::GetResponceStatePlayer(http::verb method, unsigned http_version, bool keep_alive,
       const std::string& token_input)const {
       auto method_check = CheckMethodInputRequestGet(method, http_version, keep_alive);
       if (method_check != std::nullopt) {
           return method_check.value();
       }
       auto res = ChekAutorizationDataPlayer(method, http_version, keep_alive, token_input);
       if (res != std::nullopt) {
           return res.value();
       }
       const auto & list_players = app_.GetListPlayers(model::Token{ token_input });
       const auto& list_trophei = app_.GetListTropheiOnTheMap(model::Token{ token_input });
       return MakeStringResponse(http::status::ok, json_loader::GetStateDataPlayer(list_players, list_trophei), http_version, keep_alive, method);
   }

   std::optional<RequestHandlerAPI::StringResponse> RequestHandlerAPI::ChekAutorizationDataPlayer(http::verb method, unsigned http_version, bool keep_alive
       , const std::string& token_input)const {
       if (token_input.empty() || token_input.size() < 32) {
           return ReportError(http::status::unauthorized, http_version, keep_alive, method, ErrorType::INVALID_TOKEN);
       }
       const auto & list_players = app_.GetListPlayers(model::Token{ token_input });
       if (list_players.empty()) {
           return ReportError(http::status::unauthorized, http_version, keep_alive, method, ErrorType::UNKNOWN_TOKEN);
       }
       return std::nullopt;
   }


  bool CheckCommandMove(const std::string& command_move) {
     if (command_move == "L"sv || command_move == "R"sv || command_move == "U"sv
         || command_move == "D"sv || command_move==""sv) {
         return true;
      }
     return false;
   }
  
 std::optional < model::DirectionInSpace> GetDirectionInSpace(const std::string& command_move) {
     if (command_move.empty()) {
         return std::nullopt;
     }
     if (command_move == "L"sv) {
         return model::DirectionInSpace::WEST;
     }
     if (command_move == "R"sv) {
         return model::DirectionInSpace::EAST;
     }
     if (command_move == "U"sv) {
         return model::DirectionInSpace::NORTH;
     }
     return model::DirectionInSpace::SOUTH;
 }

RequestHandlerAPI::StringResponse RequestHandlerAPI::GetResponceAction(http::verb method, unsigned http_version, bool keep_alive
    , const std::string& token_input, const std::string& body)const {
    auto method_check = CheckMethodInputRequestPost(method, http_version,keep_alive);
    if (method_check != std::nullopt) {
        return method_check.value();
    }
    std::string command_move = json_loader::ParseInputFieldsMove(body);
    bool res_delete_player = app_.CheckDeletePlayer(model::Token{ token_input });
    if (res_delete_player && command_move == "") {
        return MakeStringResponse(http::status::ok, "{}"s, http_version, keep_alive, method);
    }

    auto res = ChekAutorizationDataPlayer(method, http_version, keep_alive, token_input);
    if (res != std::nullopt) {
        return res.value();
    }
   
    if (!CheckCommandMove(command_move)) {
        return ReportError(http::status::bad_request, http_version, keep_alive, method, ErrorType::INVALID_ARGUMENT_PARSE);
    }
    auto direction_in_space = GetDirectionInSpace(command_move);
   
    if (!app_.SetSpeedDog(model::Token{ token_input }, direction_in_space)) {
        return ReportError(http::status::unauthorized, http_version, keep_alive, method, ErrorType::UNKNOWN_TOKEN);
    }
    return MakeStringResponse(http::status::ok, "{}"s, http_version, keep_alive, method);
}

 Application::SpeedDog Application::SetDirectionSpeed(model::DirectionInSpace direction, model::RealDimension speed) const {
     SpeedDog speed_dog{ 0,0 };
     switch (direction) {
     case model::DirectionInSpace::EAST: {
         speed_dog.vx = speed;
         break;
     }
     case model::DirectionInSpace::NORTH: {
         speed_dog.vy = -speed;
         break;
     }
     case model::DirectionInSpace::SOUTH: {
         speed_dog.vy = speed;
         break;
     }
     case model::DirectionInSpace::WEST: {
         speed_dog.vx = -speed;
         break;
     }
     }
     return speed_dog;
 }

 std::optional<RequestHandlerAPI::StringResponse> RequestHandlerAPI::CheckMethodInputRequestGet(http::verb method, unsigned http_version, bool keep_alive)const {
     if (method != http::verb::get && method != http::verb::head) {
         return ReportError(http::status::method_not_allowed, http_version, keep_alive, method, ErrorType::METHOD_NOT_ALLOWED,
             "GET, HEAD"sv);
     }
     return std::nullopt;
 }

 std::optional<RequestHandlerAPI::StringResponse> RequestHandlerAPI::CheckMethodInputRequestPost(http::verb method, unsigned http_version, 
     bool keep_alive)const {
     if (method != http::verb::post) {
         return ReportError(http::status::method_not_allowed, http_version, keep_alive, method, ErrorType::METHOD_NOT_ALLOWED,
             "POST"sv);
     }
     return std::nullopt;
 }

 RequestHandlerAPI::StringResponse RequestHandlerAPI::GetResponseTick(http::verb method, unsigned http_version, bool keep_alive
     , const std::string& token_input, const std::string& body)const {
     auto method_check = CheckMethodInputRequestPost(method, http_version, keep_alive);
     if (method_check != std::nullopt) {
         return method_check.value();
     }
     std::chrono::milliseconds delta_time = std::chrono::milliseconds(json_loader::ParseInputTick(body));
     app_.GameTick(delta_time);
     return MakeStringResponse(http::status::ok, "{}"s, http_version, keep_alive, method);
 }

 RequestHandlerAPI::StringResponse RequestHandlerAPI::GetResponseRecord(http::verb method, unsigned http_version, bool keep_alive
            , const std::string& target)const {
     auto method_check = CheckMethodInputRequestGet(method, http_version, keep_alive);
     if (method_check != std::nullopt) {
         return method_check.value();
     }
     json_loader::TimeOptionalParametr parametr_record = json_loader::ParseRecordRequest(target);
     if (parametr_record.max_items > MAX_ITEMS_RECORD) {
         return ReportError(http::status::bad_request, http_version, keep_alive, method, ErrorType::BAD_REQUEST,
             "GET, HEAD"sv);
     }
     auto list_record_player = app_.GetRecordPlayers(parametr_record.start, parametr_record.max_items);
     return MakeStringResponse(http::status::ok, json_loader::GetListDeletePlayer(list_record_player), http_version, keep_alive, method);
 }

 const std::unordered_map <Application::DogId, Application::DogPtr, model::DogIdHasher>& Application::GetListPlayers(const model::Token& token) const {
     static const std::unordered_map <DogId, DogPtr, model::DogIdHasher> empty_list_players{};
     auto player = game_.GetPlayerByToken(token);
     if (player == nullptr) {
         return empty_list_players;
     }
     auto session_game = player->GetSessionPtr();
     const auto& list_player = session_game->GetListPlayers();
     return list_player;
 }

 const std::unordered_map<model::Trophei::Id, model::TropheiPtr, model::TropheiIdHasher>& Application::GetListTropheiOnTheMap(const model::Token& token)const {
     static  const std::unordered_map<model::Trophei::Id, model::TropheiPtr, model::TropheiIdHasher> empty_trophei{};
     auto player = game_.GetPlayerByToken(token);
     if (player == nullptr) {
         return empty_trophei;
     }
     auto session_game = player->GetSessionPtr();
     return session_game->GetListTropheiOnTheMap();
 }

 std::pair<const Application::DogId, const model::Token> Application::GetIdAndTokenPlayer(const model::Player* player) const {
     const model::Token* token = game_.GetTokenPlayer(player);
     const DogId dog_id = player->GetIdDog();
     return { dog_id, *token };
 }

 bool Application::SetSpeedDog(const Token& token, std::optional<model::DirectionInSpace> direction_space) {
     auto player = game_.GetPlayerByToken(token);
     if (player == nullptr) {
         return false;
     }
     auto session_game = player->GetSessionPtr();
     if (direction_space == std::nullopt) {
         player->SetSpeedDog({ 0,0 });
         return true;
     }
     auto speed_on_map = session_game->GetSpeedOnMap();
     auto speed_dog_res = SetDirectionSpeed(direction_space.value(), speed_on_map);
     player->SetDirectionInSpace(direction_space.value());
     player->SetSpeedDog(speed_dog_res);
     return true;
 }

 void Application::GameTick(std::chrono::milliseconds time) {
     auto list_remove_player=game_.TickState(time, loot_gen_,trophei_on_maps_);
     CheckStopPlayers(list_remove_player);
     if (serialization_listener_ != nullptr) {
         serialization_listener_->Tick(time, game_);
     }
 }

 std::vector<player_domain::InfoPlayer> Application::GetRecordPlayers(size_t start_index, size_t record_count) {
     return data_base_.GetListPlayers(start_index, record_count);
 }

 void RequestHandlerAPI ::Start() {
     if (tick_ != std::nullopt) {
         ticker_ = std::make_shared<ticker::Ticker>(api_strand_, std::chrono::milliseconds(tick_.value()),
             [self = shared_from_this()](std::chrono::milliseconds delta)
             { self->app_.GameTick(delta); }
         );
         ticker_->Start();
     }
 }

 void  Application::CheckStopPlayers(const std::vector<model::InfoRemovePlayer>& list_remove_player) {
     if (list_remove_player.empty()) {
         return;
     }
     for (const auto& player : list_remove_player) {
         data_base_.AddPlayer(player.name, player.score, player.play_time_ms);
     }
 }

 }  // namespace http_handler 

