#include "sdk.h"
#include "json_loader.h"
#include <boost/json.hpp>
#include <string>
#include <fstream>
#include <vector>
#include <chrono>
#include <charconv>

// Этот заголовочный файл надо подключить в одном и только одном .cpp-файле программы
#include <boost/json/src.hpp>

using namespace std::literals;

static const std::string REQUEST_REVEICED = "request received"s;
static const std::string RESPONSE_SENT = "response sent"s;
static const std::string SERVER_STARTED = "server started"s;
static const std::string SERVER_EXITED = "server exited"s;
static const std::string ERROR = "error"s;

namespace json_loader {
    using namespace std::literals;
    namespace json = boost::json;

    void AddTropheiOnMaps(const boost::json::object& work_map, tropheies::TropheiesOnTheMaps& trophei_on_maps, const  model::Map::Id & map_id) {
        auto array_trophei = work_map.at(std::string(StrokeLiterals::LOOTTYPES)).as_array();
        if (array_trophei.size() == 0) {
            throw std::invalid_argument("No tropheies");
        }
        int trophei_id = 0;
        for (const auto& trophei_json : array_trophei) {
            tropheies::Trophei trophei_res;
            auto check_tr_json = trophei_json.as_object();
            auto it_name = check_tr_json.if_contains(std::string(StrokeLiterals::NAME_TROPHEI));
            auto it_file = check_tr_json.if_contains(std::string(StrokeLiterals::FILE_TROPHEI));
            auto it_type = check_tr_json.if_contains(std::string(StrokeLiterals::TYPE_TROPHEI));
            auto it_rotation = check_tr_json.if_contains(std::string(StrokeLiterals::ROTATION_TROPHEI));
            auto it_color = check_tr_json.if_contains(std::string(StrokeLiterals::COLOR_TROPHEI));
            auto it_scale = check_tr_json.if_contains(std::string(StrokeLiterals::SCALE_TROPHEI));
            auto it_value = check_tr_json.if_contains(std::string(StrokeLiterals::VALUE_TROPHEI));

            if (it_name != nullptr) {
                trophei_res.name = it_name->as_string();
            }
            if (it_file != nullptr) {
                trophei_res.file = it_file->as_string();
            }
            if (it_type != nullptr) {
                trophei_res.type = it_type->as_string();
            }
            if (it_rotation != nullptr) {
                trophei_res.rotation = static_cast<int>(it_rotation->as_int64());
            }
           
            if (it_color != nullptr) {
                trophei_res.color = it_color->as_string();
            }
            if (it_scale != nullptr) {
                trophei_res.scale = it_scale->as_double();
            }
            if (it_value != nullptr) {
                trophei_res.weight = static_cast<std::int64_t>(it_value->as_int64());
            }
            trophei_res.id =trophei_id;
            ++trophei_id;
            trophei_on_maps.AddTropheiOnMap(map_id, trophei_res);
        }

    }

    model::Map ParseMap(const boost::json::object& work_map, bool contain_dog_speed, tropheies::TropheiesOnTheMaps& trophei_on_maps
    , bool contain_capacity_bag_on_the_map) {
        model::Map::Id id_map{ std::string(work_map.at(std::string(StrokeLiterals::ID)).as_string()) };
        std::string name = std::string(work_map.at(std::string(StrokeLiterals::NAME)).as_string());
        model::Map res_map(id_map, name);

        if (contain_dog_speed) {
            res_map.SetSpeedOnMap(work_map.at(std::string(StrokeLiterals::DOGSPEED)).as_double());
        }

        if (contain_capacity_bag_on_the_map) {
            res_map.SetBagCapacity(static_cast<int>(work_map.at(std::string(StrokeLiterals::BAG_CAPACITY)).as_int64()));
        }
        AddTropheiOnMaps(work_map, trophei_on_maps, id_map);
        return res_map;
    }

    void ParseRoad(const boost::json::object& work_map, model::Map& map_res) {
        auto& list_road = work_map.at(std::string(StrokeLiterals::ROADS)).as_array();
        for (const auto& road : list_road) {
            const auto& data_road = road.as_object();
            int x0 = static_cast<int>(data_road.at(std::string(StrokeLiterals::X0)).as_int64());
            int y0 = static_cast<int>(data_road.at(std::string(StrokeLiterals::Y0)).as_int64());
            if (auto* ptr_point1 = data_road.if_contains(std::string(StrokeLiterals::Y1))) {
                int y1 = static_cast<int>(ptr_point1->as_int64());
                model::Road road_res(model::Road::VERTICAL, { x0,y0 }, y1);
                map_res.AddRoad(road_res);
                continue;
            }
            if (auto* ptr_point2 =data_road.if_contains(std::string(StrokeLiterals::X1))) {
                int x1 = static_cast<int>(ptr_point2->as_int64());
                model::Road road_res(model::Road::HORIZONTAL, { x0,y0 }, x1);
                map_res.AddRoad(road_res);
                continue;
            }
        }
    }

    void ParseBuildings(const boost::json::object& work_map, model::Map& map_res) {
        const auto& list_buildings = work_map.at(std::string(StrokeLiterals::BUILDINGS)).as_array();
        for (const auto& building : list_buildings) {
            const auto& data_building = building.as_object();
            int x = static_cast<int>(data_building.at(std::string(StrokeLiterals::X)).as_int64());
            int y = static_cast<int>(data_building.at(std::string(StrokeLiterals::Y)).as_int64());
            int w = static_cast<int>(data_building.at(std::string(StrokeLiterals::W)).as_int64());
            int h = static_cast<int>(data_building.at(std::string(StrokeLiterals::H)).as_int64());
            model::Building build_res({ {x,y}, {w,h} });
            map_res.AddBuilding(build_res);
        }
    }

    void ParseOffice(const boost::json::object& work_map, model::Map& map_res) {
        const auto& list_office = work_map.at(std::string(StrokeLiterals::OFFICES)).as_array();
        for (const auto& office : list_office) {
            const auto& data_office = office.as_object();
            model::Office::Id id{ std::string(data_office.at(std::string(StrokeLiterals::ID)).as_string()) };
            int x = static_cast<int>(data_office.at(std::string(StrokeLiterals::X)).as_int64());
            int y = static_cast<int>(data_office.at(std::string(StrokeLiterals::Y)).as_int64());
            int off_x = static_cast<int>(data_office.at(std::string(StrokeLiterals::OFFSETX)).as_int64());
            int off_y = static_cast<int>(data_office.at(std::string(StrokeLiterals::OFFSETY)).as_int64());
            model::Office office_result(id, { x,y }, { off_x,off_y });
            map_res.AddOffice(office_result);
        }
    }
    
    loot_gen::LootGenerator LoadGame(const std::filesystem::path& json_path, model::Game &game, tropheies::TropheiesOnTheMaps & trophei_on_maps) {
        std::string json_file_str = ""s;
        std::string str = "";
        double default_speed = 1.0;
        int default_bag_capacity = 3;

        std::ifstream input(json_path);

        if (!input) {
            throw std::runtime_error(
                "Cannot open JSON file: " + json_path.string()
            );
        }

        while (std::getline(input, str)) {
            json_file_str += str;
        }

        boost::json::value json_file;

        try {
            json_file = json::parse(json_file_str);
        }
        catch (const std::exception& e) {
            throw std::runtime_error(std::string("JSON parse error: ") + e.what());
        }

        auto json_obj = json_file.as_object();

        auto * ptr_default_speed = json_obj.if_contains(std::string(StrokeLiterals::DEFDOGSPEED));
        default_speed = ptr_default_speed ? ptr_default_speed->as_double() : 1.0;

        auto* ptr_default_bag_capacity = json_obj.if_contains(std::string(StrokeLiterals::DEF_BAG_CAPACITY));
        default_bag_capacity = ptr_default_bag_capacity ? static_cast<int>(ptr_default_bag_capacity->as_int64()) : 3;

        auto ptr_dog_retirement_time = json_obj.if_contains(std::string(StrokeLiterals::DOG_RETIREMENT_TIME));
        if (ptr_dog_retirement_time) {
            auto dog_retirement_time = (ptr_dog_retirement_time->as_double());
            game.SetTimeRemovePlayer(std::chrono::milliseconds(static_cast<int>(dog_retirement_time*MILLISECONDS_PER_SECOND)));
        }

        auto list_maps = json_obj.at(std::string(StrokeLiterals::MAPS)).as_array();
        for (const auto& maps : list_maps) {
            auto& work_map = maps.as_object();

            auto * ptr_contains_dog_speed = work_map.if_contains(std::string(StrokeLiterals::DOGSPEED));
            auto* ptr_bag_capacity_on_the_map = work_map.if_contains(std::string(StrokeLiterals::BAG_CAPACITY));

            model::Map map_res = ParseMap(work_map, ptr_contains_dog_speed!=nullptr, trophei_on_maps, ptr_bag_capacity_on_the_map!=nullptr);


            if (!ptr_contains_dog_speed && ptr_default_speed) {
                map_res.SetSpeedOnMap(default_speed);
            }

            if (!ptr_bag_capacity_on_the_map && ptr_default_bag_capacity) {
                map_res.SetBagCapacity(default_bag_capacity);
            }

            ParseRoad(work_map, map_res);
            ParseBuildings(work_map, map_res);
            ParseOffice(work_map, map_res);
            game.AddMap(map_res);
        }

        json::object loot_generator = json_obj.at(std::string(StrokeLiterals::LOOT_GENERATOR_CONFIG)).as_object();

        auto period = std::chrono::milliseconds(static_cast<int>(loot_generator[std::string(StrokeLiterals::PERIOD_LOOT_GENERATOR)].as_double()));
        auto probability = loot_generator[std::string(StrokeLiterals::PROBABILITY_LOOT_GENEATOR)].as_double();
        return loot_gen::LootGenerator{period, probability};
    }

    std::string GetListMaps(const model::Game::Maps& list_maps) {
        json::array list_maps_json;
        for (const auto& map : list_maps) {
            json::object map_json;
            map_json[std::string(StrokeLiterals::ID)] = *map.GetId();
            map_json[std::string(StrokeLiterals::NAME)] = map.GetName();
            list_maps_json.push_back(map_json);
        }
        return json::serialize(list_maps_json);
    }

    void AddAnswerRoads(json::object & answer, const model::Map::Roads& roads) {
        json::array roads_json;
        for (const auto& road : roads) {
            model::Point start = road.GetStart();
            auto end = road.GetEnd();
            json::object road_json;
            road_json[std::string(StrokeLiterals::X0)] = start.x;
            road_json[std::string(StrokeLiterals::Y0)] = start.y;
            if (road.IsHorizontal()) {
                road_json[std::string(StrokeLiterals::X1)] = end.x;
            }
            else {
                road_json[std::string(StrokeLiterals::Y1)] = end.y;
            }
            roads_json.push_back(road_json);
        }
        answer[std::string(StrokeLiterals::ROADS)] = roads_json;
    }

    void AddAnswerBuildings(json::object& answer, const model::Map::Buildings &buildings) {
        json::array buildings_json;
        for (const auto& build : buildings) {
            auto bounds = build.GetBounds();
            json::object build_json;
            build_json[std::string(StrokeLiterals::X)] = bounds.position.x;
            build_json[std::string(StrokeLiterals::Y)] = bounds.position.y;
            build_json[std::string(StrokeLiterals::W)] = bounds.size.width;
            build_json[std::string(StrokeLiterals::H)] = bounds.size.height;
            buildings_json.push_back(build_json);
        }
        answer[std::string(StrokeLiterals::BUILDINGS)] = buildings_json;
    }

    void AddAnswerOffices(json::object& answer, const model::Map::Offices& offices) {
        json::array offices_json;
        for (const auto& office : offices) {
            const auto id = office.GetId();
            const auto pos = office.GetPosition();
            const auto offset = office.GetOffset();
            json::object office_json;
            office_json[std::string(StrokeLiterals::ID)] = *id;
            office_json[std::string(StrokeLiterals::X)] = pos.x;
            office_json[std::string(StrokeLiterals::Y)] = pos.y;
            office_json[std::string(StrokeLiterals::OFFSETX)] = offset.dx;
            office_json[std::string(StrokeLiterals::OFFSETY)] = offset.dy;
            offices_json.push_back(office_json);
        }
        answer[std::string(StrokeLiterals::OFFICES)] = offices_json;
    }

    void AddAnswerTropheies(json::object& answer, const std::vector<tropheies::Trophei>& list_trophei) {
        if (list_trophei.empty()) {
            answer[std::string(StrokeLiterals::LOOTTYPES)] = {};
            return;
        }
        json::array trophei_res;
        for (const auto& trophei_model : list_trophei) {
            json::object trophei;
            if (trophei_model.name.has_value()) {
                trophei[std::string(StrokeLiterals::NAME_TROPHEI)] = trophei_model.name.value();
            }
            if (trophei_model.file.has_value()) {
                trophei[std::string(StrokeLiterals::FILE_TROPHEI)] = trophei_model.file.value();
            }
            if (trophei_model.type.has_value()) {
                trophei[std::string(StrokeLiterals::TYPE_TROPHEI)] = trophei_model.type.value();
            }
            if (trophei_model.rotation.has_value()) {
                trophei[std::string(StrokeLiterals::ROTATION_TROPHEI)] = trophei_model.rotation.value();
            }
            if (trophei_model.color.has_value()) {
                trophei[std::string(StrokeLiterals::COLOR_TROPHEI)] = trophei_model.color.value();
            }
           if (trophei_model.scale.has_value()) {
                trophei[std::string(StrokeLiterals::SCALE_TROPHEI)] = trophei_model.scale.value();
            }
            trophei[std::string(StrokeLiterals::VALUE_TROPHEI)] = trophei_model.weight;
            trophei_res.push_back(trophei);
        }
        answer[std::string(StrokeLiterals::LOOTTYPES)] = trophei_res;
    }

    std::string GetFullInfoMap(const model::Map & map, const std::vector<tropheies::Trophei>& list_trophei) {
        json::object answer;
        auto map_id = *map.GetId();
        answer[std::string(StrokeLiterals::ID)] = map_id;
        answer[std::string(StrokeLiterals::NAME)] = map.GetName();
        auto roads = map.GetRoads();
        AddAnswerRoads(answer, roads);
        auto buildings = map.GetBuildings();
        AddAnswerBuildings(answer, buildings);
        auto offices = map.GetOffices();
        AddAnswerOffices(answer, offices);
        AddAnswerTropheies(answer, list_trophei);
        return json::serialize(answer);
    }

    std::string GetAnswerError(std::string_view code, const std::string_view message) {
        json::object answer;
        answer[std::string(StrokeLiterals::CODE)] = std::string(code);
        answer[std::string(StrokeLiterals::MESSAGE)] = std::string(message);
        return json::serialize(answer);
    }

    std::string GetAnswerMapNotFound() {
        json::object answer;
        answer[std::string(StrokeLiterals::CODE)] = "mapNotFound";
        answer[std::string(StrokeLiterals::MESSAGE)] = "Map not found";
        return json::serialize(answer);
    }

    std::string GetMethodNotAllowed() {
        json::object answer;
        answer[std::string(StrokeLiterals::CODE)] = "invalidMethod";
        answer[std::string(StrokeLiterals::MESSAGE)] = "Only POST method is expected";
        return json::serialize(answer);
    }

   std::string GetLogRequestTime(const std::string& time, const std::string& ip_adress, const std::string& URI, const std::string& method){
        json::object request;
        request[std::string(StrokeLiterals::TIMESTAMP)] = time;
        json::object data;
        data[std::string(StrokeLiterals::IP)] = ip_adress;
        data[std::string(StrokeLiterals::URI)] = URI;
        data[std::string(StrokeLiterals::METHOD)] = method;
        request[std::string(StrokeLiterals::DATA)] = data;
        request[std::string(StrokeLiterals::MESSAGE)] = REQUEST_REVEICED;
        return json::serialize(request);
    }

   std::string GetLogResponse(const std::string& time, const std::string& ip_adress,int response_time, int status_code, const std::string &content_type) {
       json::object response;
       response[std::string(StrokeLiterals::TIMESTAMP)] = time;
       json::object data;
       data[std::string(StrokeLiterals::IP)] = ip_adress;
       data[std::string(StrokeLiterals::RESP_TIME)] = response_time;
       data[std::string(StrokeLiterals::CODE)] = status_code;
       data[std::string(StrokeLiterals::CONT_TYPE)] = content_type;
       response[std::string(StrokeLiterals::DATA)] = data;
       response[std::string(StrokeLiterals::MESSAGE)] = RESPONSE_SENT;
       return json::serialize(response);

   }

   std::string GetLogStartServer(const std::string& time, int port, const std::string& ip_adress) {
       json::object server_start;
       server_start[std::string(StrokeLiterals::TIMESTAMP)] = time;
       json::object data;
       data[std::string(StrokeLiterals::PORT)] = port;
       data[std::string(StrokeLiterals::ADDR)] = ip_adress;
       server_start[std::string(StrokeLiterals::DATA)] = data;
       server_start[std::string(StrokeLiterals::MESSAGE)] = SERVER_STARTED;
       return json::serialize(server_start);
   }

   std::string GetLogStopServer(const std::string& time, int code, std::string error) {
       json::object server_stop;
       server_stop[std::string(StrokeLiterals::TIMESTAMP)] = time;
       json::object data;
       data[std::string(StrokeLiterals::CODE)] = code;
       if (error != ""s) {
           data[std::string(StrokeLiterals::EXP)] = error;
       }
       server_stop[std::string(StrokeLiterals::DATA)] = data;
       server_stop[std::string(StrokeLiterals::MESSAGE)] = SERVER_EXITED;
       return json::serialize(server_stop);
   }

   std::string GetLogError(const std::string& time, int code, const std::string& text_error, const std::string& where_error) {
       json::object error;
       error[std::string(StrokeLiterals::TIMESTAMP)] = time;
       json::object data;
       data[std::string(StrokeLiterals::CODE)] = code;
       data[std::string(StrokeLiterals::TEXT)] = text_error;
       data[std::string(StrokeLiterals::WHERE)] = where_error;
       error[std::string(StrokeLiterals::DATA)] = data;
       error[std::string(StrokeLiterals::MESSAGE)] = ERROR;
       return json::serialize(error);
   }

   void ParseNameDogAndIdMap(std::string& name_dog, std::string& id_map, const std::string& body_request) {
       json::value body_json;
       try {
           body_json = json::parse(body_request);
       }
       catch (const std::exception& e) {
           throw std::runtime_error(std::string("JSON parse error: ") + e.what());
       }
       auto json_obj = body_json.as_object();
       name_dog = json_obj[std::string(StrokeLiterals::USERNAME)].as_string().c_str();
       id_map = json_obj[std::string(StrokeLiterals::MAP_ID)].as_string().c_str();
   }

   std::string GetDataForPlayer(std::uint64_t id, const std::string& token) {
       json::object data_player;
       data_player[std::string(StrokeLiterals::AUTH_TOKEN)] = token;
       data_player[std::string(StrokeLiterals::PLAYER_ID)] = id;
       return json::serialize(data_player);
   }

   std::string GetListPlayer(const std::unordered_map<model::Dog::Id, model::DogPtr, model::DogIdHasher>& list_players) {
       json::object list_player;
       if (!list_players.empty()) {
           for (auto it = list_players.begin(); it != list_players.end(); ++it) {
               json::object player;
               player[std::string(StrokeLiterals::NAME)] = it->second->GetNameDog();
               list_player[std::to_string(*(it->first))] = player;
           }
       }
       return json::serialize(list_player);
   }

   std::string ParseInputTokenPlayer(const std::string& token_input) {
       constexpr std::string_view prefix = "Bearer ";
       std::string token_input_parse = token_input;
       if (token_input.starts_with(prefix)) {
           token_input_parse = token_input.substr(prefix.size());
       }
       return token_input_parse;
   }

   void GetListTropheiForPlayer(model::DogPtr dog, json::array& list_trophei) {
       const auto& list_trophei_on_the_bag = dog->GetListTropheiOntheBag();
       if (list_trophei_on_the_bag.empty()) {
           return;
       }
       for (const auto& trophei : list_trophei_on_the_bag) {
           json::object obj;
           obj[std::string(StrokeLiterals::ID_TROPHEI)] = *trophei->GetIdTrophei();
           obj[std::string(StrokeLiterals::TYPE_TROPHEI)] = trophei->GetTypeTrohei();
           list_trophei.push_back(obj);
       }
   }

   std::string GetStateDataPlayer(const std::unordered_map<model::Dog::Id, model::DogPtr, model::DogIdHasher>& list_players, 
       const std::unordered_map<model::Trophei::Id, model::TropheiPtr, model::TropheiIdHasher>& list_tropheies) {
       json::object result;
       json::object root;
       for (auto it = list_players.begin(); it != list_players.end(); ++it) {
           json::object player;
           std::int64_t id_player = *it->first;
           json::array pos;
           auto coord_dog = it->second->GetCoordDog();
           auto speed_dog = it->second->GetSpeedDog();
           auto dir = it->second->GetDirectionInSpace();

           player[std::string(StrokeLiterals::POS)] = { coord_dog.x, coord_dog.y };
           player[std::string(StrokeLiterals::SPEED)] = { speed_dog.vx, speed_dog.vy };
           player[std::string(StrokeLiterals::DIR)] = TranslateDirectionInSpace(dir);

           json::array bag = {};
           GetListTropheiForPlayer(it->second, bag);
           player[std::string(StrokeLiterals::BAG_PLAYER)] = bag;

           player[std::string(StrokeLiterals::PLAYER_SCORE)] = it->second->GetRatingPlayer();

           root[std::to_string(id_player)] = player;          
       }
       result[std::string(StrokeLiterals::PLAYERS)] = root;

       json::object lost_object;
       for (auto it = list_tropheies.begin(); it != list_tropheies.end(); ++it) {
           json::object trophei;
           auto id_trophei = *it->first;
           trophei[std::string(StrokeLiterals::TYPE_TROPHEI)] = it->second->GetTypeTrohei();
           trophei[std::string(StrokeLiterals::POS_TROPHEI)] = { it->second->GetPosTrophei().x, it->second->GetPosTrophei().y };
           lost_object[std::to_string(id_trophei)] = trophei;
       }
       result[std::string(StrokeLiterals::LOST_OBJECT)] = lost_object;
       return json::serialize(result);
   }

   std::string ParseInputFieldsMove(const std::string& body) {
       json::value body_move;
       try {
           body_move = json::parse(body);
       }
       catch (const std::exception& e) {
           throw std::runtime_error(std::string("JSON parse error: ") + e.what());
       }
       auto json_object = body_move.as_object();
       return json_object[std::string(StrokeLiterals::MOVE)].as_string().c_str();
   }

   std::string TranslateDirectionInSpace(model::DirectionInSpace direction) {
       switch (direction) {
       case model::DirectionInSpace::EAST: {
           return "R"s;
       }
       case model::DirectionInSpace::NORTH: {
           return "U"s;
       }
       case model::DirectionInSpace::SOUTH: {
           return "D"s;
       }
       }
       return "L"s;
   }

   int ParseInputTick(const std::string& body) {
       json::value body_time; 
       try {
           body_time = json::parse(body);
       }
       catch (const std::exception& e) {
           throw std::runtime_error(std::string("JSON parse error: ") + e.what());
       }
       auto json_object = body_time.as_object();
       return static_cast<int>(json_object[std::string(StrokeLiterals::TIME_DELTA)].as_int64());
   }

   std::optional<int> GetParametr(std::string_view query, std::string_view parametr) {
       size_t pos = 0;

       // Ищем параметр правильно, проверяя, что перед ним стоит '?' или '&'
       while ((pos = query.find(parametr, pos)) != std::string_view::npos) {
           // Проверяем границу слева: параметр должен быть в начале строки или после '&'
           bool left_ok = (pos == 0 || query[pos - 1] == '&');
           // Проверяем границу справа: после имени параметра должен идти знак '='
           bool right_ok = (pos + parametr.length() < query.length() && query[pos + parametr.length()] == '=');

           if (left_ok && right_ok) {
               // Нашли точное совпадение!
               size_t value_start = pos + parametr.length() + 1;
               size_t value_end = query.find('&', value_start);

               if (value_end == std::string_view::npos) {
                   value_end = query.length();
               }

               std::string_view value_str = query.substr(value_start, value_end - value_start);

               // Безопасно парсим число без исключений и аллокаций
               int value = 0;
               auto [ptr, ec] = std::from_chars(value_str.data(), value_str.data() + value_str.size(), value);

               if (ec == std::errc()) {
                   return value; // Успешно распарсили
               }
               return std::nullopt; // Ошибка парсинга (не число или overflow)
           }

           // Если это было ложное совпадение (например, restart вместо start), ищем дальше
           pos += parametr.length();
       }

       return std::nullopt;
   }

   TimeOptionalParametr ParseRecordRequest(const std::string& target) {
       TimeOptionalParametr result;
       auto pos = target.find('?');
       if (pos == std::string::npos) { // Исправлено: find на std::string возвращает std::string::npos
           return result;
       }

       std::string_view query = std::string_view(target).substr(pos + 1);

       // Прямое присваивание через std::optional
       if (auto start = GetParametr(query, StrokeLiterals::START)) {
           result.start = *start;
       }
       if (auto max_items = GetParametr(query, StrokeLiterals::MAX_ITEMS)) {
           result.max_items = *max_items;
       }

       return result;
   }
   

   std::string GetListDeletePlayer(const std::vector<player_domain::InfoPlayer>& list_players) {
       json::array result;
       for (const auto& player : list_players) {
           json::object stroke;
           stroke[std::string(StrokeLiterals::NAME)] = player.name;
           stroke[std::string(StrokeLiterals::PLAYER_SCORE)] = player.score;
           double time_seconds = static_cast<double>(player.play_time_ms) / MILLISECONDS_PER_SECOND;
           stroke[std::string(StrokeLiterals::PLAY_TIME)] = time_seconds;
           result.push_back(stroke);
       }
       return json::serialize(result);
   }
}  // namespace json_loader
