#include "model_serialization.h"
#include <boost/archive/text_oarchive.hpp>
#include <fstream>

namespace serialization {

    [[nodiscard]] model::TropheiPtr TropheiRepr::Restore() const {
        auto ptr_trophei = std::make_shared<model::Trophei>(id_type_trophei_, pos_, weight_);
        ptr_trophei->SetIdTophei(model::Trophei::Id{ id_trophei_ });
        return ptr_trophei;
    }

    const model::Road* DogRepr::GetCurrentlyRoad(const model::Map& map)const {
        if (start_roads_.y == end_roads_.y) {
            const auto& list_road = map.GetHorizontalRoadByCoord(start_roads_.y);
            if (list_road.empty()) {
                return nullptr;
            }
            for (const auto& road : list_road) {
                if (road.GetStart() == start_roads_ && road.GetEnd() == end_roads_) {
                    return &road;
                }
            }
        }
        else if (start_roads_.x == end_roads_.x) {
            const auto& list_road = map.GetVerticalRoadByCoord(end_roads_.x);
            if (list_road.empty()) {
                return nullptr;
            }
            for (const auto& road : list_road) {
                if (road.GetStart() == start_roads_ && road.GetEnd() == end_roads_) {
                    return &road;
                }
            }
            return nullptr;
        }
    }

    [[nodiscard]] model::SessionPtr  GameSessionRepr::Restore(const model::Game& game) const { ///////GAME ли или может что другое???????
        const auto* map = game.FindMap(model::Map::Id{ id_map_ });
        if (map == nullptr) {
            throw std::invalid_argument("Error Restore! Error id map!");
        }
        auto session_ptr = std::make_shared<model::GameSession>(map);
        session_ptr->SetId(model::GameSession::Id{ id_ });
        session_ptr->SetCountTropheiOnTheMap(count_trophei_on_map_);
        for (auto it = dog_by_id_.begin(); it != dog_by_id_.end(); ++it) {
            model::DogPtr dog = it->second.Restore(map);
            session_ptr->AddDog(model::Dog::Id{ it->first }, dog);
        }
        for (auto it = trophei_by_id_.begin(); it != trophei_by_id_.end(); ++it) {
            session_ptr->AddTrophei(model::Trophei::Id{ it->first }, it->second.Restore());
        }
        return session_ptr;
    }

    [[nodiscard]] model::Player PlayerRepr::Restore(const model::Game& game)const  {
        auto sessionptr = game.GetGameSessiaByIdMap(model::Map::Id{ id_map_ });
        if (sessionptr == nullptr) {
            throw std::invalid_argument("Error Restore Player!  Error Id Map!");
        }
        auto dog_ptr = sessionptr->GetDogById(model::Dog::Id{ id_dog_ });
        if (dog_ptr == nullptr) {
            throw std::invalid_argument("Error Restore Player!  Error Id Dog!");
        }
        return model::Player(sessionptr, dog_ptr);
    }

    [[nodiscard]] void PlayersRepr::Restore(model::Game& game)const {
        model::Players& players_res = game.GetPlayersGame();
        for (auto it = players_.begin(); it != players_.end(); ++it) {
            auto player = it->Restore(game);
            auto id_dog = player.GetIdDog();
            auto it_token = token_by_id_dog_.find(*id_dog);
            if (it_token == token_by_id_dog_.end()) {
                throw std::invalid_argument("Error Restore Players! Error Dog ID!");
            }
            std::string token = it_token->second;
            model::Token token_player{ token };
            players_res.AddPlayer(player, token_player);
        }
    }

    void GameState::Restore(model::Game& game) const {
        for (auto it = sessions_.begin(); it != sessions_.end(); ++it) {
            game.AddSessionGame(it->second.Restore(game));
        }
        players_game_.Restore(game);
        model::Dog::SetGlobalIdDog(counter_game_.id_dog_);
        model::Trophei::SetGlobalIdTrophei(counter_game_.id_trophei_);
        model::GameSession::SetGlobalId(counter_game_.id_session_);
    }

    void SerializationListener::Tick(std::chrono::milliseconds delta, model::Game& game) {
        time_since_save_ += delta;
        if (time_since_save_ >= period_update_) {
            SaveGame(game);
            time_since_save_ = 0ms;
        }
    }

    void SerializationListener::SaveGame(model::Game& game) {
        auto temp_path = res_state_path_;
        temp_path += ".tmp";
        std::ofstream output(temp_path);
        if (!output) {
            throw std::runtime_error(
                "Cannot open TEMP STATE FILE file: " + temp_path.string()
            );
        }
        GameState game_state(game);
        boost::archive::text_oarchive oa{ output };
        oa << game_state;
        output.close();
        std::filesystem::remove(res_state_path_);
        std::filesystem::rename(temp_path, res_state_path_);
    }
}