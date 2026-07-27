#pragma once

#include <filesystem>
#include "model.h"
#include <string>
#include <string_view>
#include <unordered_map>
#include <chrono>
#include "loot_generator.h"
#include <vector>
#include "player_pstgre.h"

namespace json_loader {
    

struct StrokeLiterals {
        constexpr static std::string_view X0 = "x0";
        constexpr static std::string_view X = "x";
        constexpr static std::string_view Y = "y";
        constexpr static std::string_view W = "w";
        constexpr static std::string_view H = "h";
        constexpr static std::string_view OFFSETX = "offsetX";
        constexpr static std::string_view OFFSETY = "offsetY";
        constexpr static std::string_view Y0 = "y0";
        constexpr static std::string_view X1 = "x1";
        constexpr static std::string_view Y1 = "y1"; 
        constexpr static std::string_view NAME = "name";
        constexpr static std::string_view ROADS = "roads";
        constexpr static std::string_view ID = "id";
        constexpr static std::string_view BUILDINGS = "buildings";
        constexpr static std::string_view OFFICES = "offices";
        constexpr static std::string_view DEFDOGSPEED = "defaultDogSpeed";
        constexpr static std::string_view DOGSPEED = "dogSpeed";
        constexpr static std::string_view MAPS = "maps";
        constexpr static std::string_view CODE = "code";
        constexpr static std::string_view MESSAGE = "message";
        constexpr static std::string_view TIMESTAMP = "timestamp";
        constexpr static std::string_view IP = "ip";
        constexpr static std::string_view URI = "URI";
        constexpr static std::string_view METHOD = "method";
        constexpr static std::string_view DATA = "data";
        constexpr static std::string_view TEXT = "text";
        constexpr static std::string_view WHERE = "where";
        constexpr static std::string_view USERNAME = "userName";
        constexpr static std::string_view MAP_ID = "mapId";
        constexpr static std::string_view AUTH_TOKEN = "authToken";
        constexpr static std::string_view PLAYER_ID = "playerId";
        constexpr static std::string_view PLAYERS = "players";
        constexpr static std::string_view POS = "pos";
        constexpr static std::string_view SPEED = "speed";
        constexpr static std::string_view DIR = "dir";
        constexpr static std::string_view MOVE = "move";
        constexpr static std::string_view TIME_DELTA = "timeDelta";
        constexpr static std::string_view PORT = "port";
        constexpr static std::string_view ADDR = "address";
        constexpr static std::string_view EXP = "exception";
        constexpr static std::string_view RESP_TIME = "response time";
        constexpr static std::string_view CONT_TYPE = "content_type";
        constexpr static std::string_view NAME_TROPHEI = "name";
        constexpr static std::string_view FILE_TROPHEI = "file";
        constexpr static std::string_view ID_TROPHEI = "id";
        constexpr static std::string_view TYPE_TROPHEI = "type";
        constexpr static std::string_view ROTATION_TROPHEI = "rotation";
        constexpr static std::string_view COLOR_TROPHEI = "color";
        constexpr static std::string_view SCALE_TROPHEI = "scale";
        constexpr static std::string_view LOOTTYPES = "lootTypes";
        constexpr static std::string_view LOOT_GENERATOR_CONFIG = "lootGeneratorConfig";
        constexpr static std::string_view PERIOD_LOOT_GENERATOR = "period";
        constexpr static std::string_view PROBABILITY_LOOT_GENEATOR = "probability";
        constexpr static std::string_view LOST_OBJECT = "lostObjects";
        constexpr static std::string_view POS_TROPHEI = "pos";
        constexpr static std::string_view DEF_BAG_CAPACITY = "defaultBagCapacity";
        constexpr static std::string_view BAG_CAPACITY = "bagCapacity";
        constexpr static std::string_view BAG_PLAYER = "bag";
        constexpr static std::string_view VALUE_TROPHEI = "value";
        constexpr static std::string_view PLAYER_SCORE = "score";
        constexpr static std::string_view DOG_RETIREMENT_TIME = "dogRetirementTime";
        constexpr static std::string_view START = "start";
        constexpr static std::string_view MAX_ITEMS = "maxItems";
        constexpr static std::string_view PLAY_TIME = "playTime";
    };

static const int MILLISECONDS_PER_SECOND = 1000;
struct TimeOptionalParametr {
    int start=0;
    int max_items=100;
};

loot_gen::LootGenerator LoadGame(const std::filesystem::path& json_path, model::Game &game, tropheies::TropheiesOnTheMaps & trophei_on_maps);
std::string GetListMaps(const model::Game::Maps& list_maps);
std::string GetFullInfoMap(const model::Map& map, const std::vector<tropheies::Trophei>& list_trophei);
std::string GetAnswerError(std::string_view code, const std::string_view message);
std::string GetAnswerMapNotFound();
std::string GetMethodNotAllowed();
std::string GetLogRequestTime(const std::string & time, const std::string & ip_adress, const std::string & URI, const std::string & method);
std::string GetLogResponse(const std::string& time, const std::string& ip_adress, int response_time, int status_code, const std::string &content_type);
std::string GetLogStartServer(const std::string& time, int port, const std::string& ip_adress);
std::string GetLogStopServer(const std::string& time, int code, std::string error="");
std::string GetLogError(const std::string & time,int code, const std::string & text_error, const std::string & where_error);
std::string GetDataForPlayer(std::uint64_t id, const std::string& token);
std::string GetListPlayer(const std::unordered_map<model::Dog::Id, model::DogPtr, model::DogIdHasher>& list_players);
std::string GetStateDataPlayer(const std::unordered_map<model::Dog::Id, model::DogPtr, model::DogIdHasher>& list_players, 
    const std::unordered_map<model::Trophei::Id, model::TropheiPtr, model::TropheiIdHasher>& list_tropheies);
void ParseNameDogAndIdMap(std::string& name_dog, std::string& id_map, const std::string& body_request);
std::string ParseInputTokenPlayer(const std::string& token_input);
std::string ParseInputFieldsMove(const std::string& body);
std::string TranslateDirectionInSpace(model::DirectionInSpace direction);
int ParseInputTick(const std::string& body);
TimeOptionalParametr ParseRecordRequest(const std::string& target);
std::string GetListDeletePlayer(const std::vector<player_domain::InfoPlayer>& list_players);
}  // namespace json_loader
