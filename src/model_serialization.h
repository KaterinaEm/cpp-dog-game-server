#pragma once
#include <boost/serialization/vector.hpp>
#include <boost/serialization/unordered_map.hpp>
#include <boost/serialization/deque.hpp>
#include <boost/serialization/string.hpp>
#include "model.h"
#include <exception>
#include <memory>
#include <unordered_map>
#include <deque>
#include <chrono>
#include <filesystem>
#include <string>

namespace model {
    template <typename Archive>
    void serialize(Archive& ar, Point& point, [[maybe_unused]] const unsigned version) {
        ar& point.x;
        ar& point.y;
    }

    template <typename Archive>
    void serialize(Archive& ar, CoordTrophei& coord, [[maybe_unused]] const unsigned version) {
        ar& coord.x;
        ar& coord.y;
    }

    template <typename Archive>
    void serialize(Archive& ar, CoordDog& coord, [[maybe_unused]] const unsigned version) {
        ar& coord.x;
        ar& coord.y;
    }

    template <typename Archive>
    void serialize(Archive& ar, SpeedDog& speed, [[maybe_unused]] const unsigned version) {
        ar& speed.vx;
        ar& speed.vy;
    }

    struct CounterIdGame {
        std::uint64_t id_trophei_ = 0;
        std::uint64_t id_dog_ = 0;
        std::uint64_t id_session_ = 0;

        template<class Archive>
        void serialize(Archive& ar, [[maybe_unused]] const unsigned int version) {
            ar& id_trophei_;
            ar& id_dog_;
            ar& id_session_;
        }
    };
}




namespace serialization {
    using namespace std::literals;
    class TropheiRepr {
    public:
        TropheiRepr() = default;

        explicit TropheiRepr(const model::Trophei& trophei)
            :id_trophei_(*trophei.GetIdTrophei())
            , id_type_trophei_(trophei.GetTypeTrohei())
            , weight_(trophei.GetWeight())
            , pos_(trophei.GetPosTrophei()) {
        }

        [[nodiscard]] model::TropheiPtr Restore() const;

        template <typename Archive>
        void serialize(Archive& ar, [[maybe_unused]] const unsigned version) {
            ar& id_trophei_;
            ar& id_type_trophei_;
            ar& weight_;
            ar& pos_;
        }

    private:
        std::uint64_t id_trophei_;
        int id_type_trophei_;
        std::int64_t weight_;
        model::CoordTrophei pos_;
    };

    class DogRepr {
    public:
        DogRepr() = default;

        explicit DogRepr(const model::Dog& dog)
            : id_(dog.GetIdDog())
            , name_(dog.GetNameDog())
            , pos_(dog.GetCoordDog())
            , speed_dog_(dog.GetSpeedDog())
            , dir_in_space_dog_(dog.GetDirectionInSpace())
            , raiting_(dog.GetRatingPlayer()) {
            const auto& road = dog.GetCurrentlyRoad();
            start_roads_ = road->GetStart();
            end_roads_ = road->GetEnd();
            const auto& list_trophei = dog.GetListTropheiOntheBag();
            for (const auto& trophei : list_trophei) {
                list_trophei_.push_back(TropheiRepr{ *trophei.get() });
            }
        }

        [[nodiscard]] model::DogPtr Restore(const model::Map* map) const {
            auto dog_res = std::make_shared<model::Dog>(name_);
            dog_res->SetIdDog(id_);
            dog_res->SetCoordDog(pos_);
            dog_res->SetSpeedDog(speed_dog_);
            dog_res->SetDirectionInSpace(dir_in_space_dog_);
            dog_res->SetRaitingPlayer(raiting_);
            const auto* cur_road = GetCurrentlyRoad(*map);
            if (cur_road == nullptr) {
                throw std::invalid_argument("Error Restore road on Dog!");
            }
            else {
                dog_res->SetCurrentlyRoad(cur_road);
            }
            for (const auto& trophei : list_trophei_) {
                dog_res->AddTropheiOntheBag(trophei.Restore());
            }
            return dog_res;
        }

        template <typename Archive>
        void serialize(Archive& ar, [[maybe_unused]] const unsigned version) {
            ar&* id_;
            ar& name_;
            ar& pos_;
            ar& speed_dog_;
            ar& dir_in_space_dog_;
            ar& raiting_;
            ar& start_roads_;
            ar& end_roads_;
            ar& list_trophei_;
        }

    private:
        model::Dog::Id id_ = model::Dog::Id{ 0u };
        std::string name_;
        model::CoordDog pos_;
        model::SpeedDog speed_dog_;
        model::DirectionInSpace dir_in_space_dog_{ model::DirectionInSpace::NORTH };
        std::uint64_t raiting_;
        model::Point start_roads_;
        model::Point end_roads_;
        std::vector<TropheiRepr> list_trophei_;

        const model::Road* GetCurrentlyRoad(const model::Map& map)const;
    };

    class GameSessionRepr {
    public:
        GameSessionRepr() = default;
        explicit GameSessionRepr(const model::SessionPtr session)
            : id_(*session->GetId())
            , id_map_(*session->GetIdMap())
            , count_trophei_on_map_(session->GetCountTropheiOnTheMap())
        {
            const auto& list_player = session->GetListPlayers();
            for (auto it = list_player.begin(); it != list_player.end(); ++it) {
                dog_by_id_[*it->first] = DogRepr{ *it->second.get() };
            }
            const auto& list_trophei = session->GetListTropheiOnTheMap();
            for (auto it = list_trophei.begin(); it != list_trophei.end(); ++it) {
                trophei_by_id_[*it->first] = TropheiRepr{ *it->second.get() };
            }
        }

        [[nodiscard]] model::SessionPtr Restore(const model::Game& game) const;

        template <typename Archive>
        void serialize(Archive& ar, [[maybe_unused]] const unsigned version) {
            ar& id_;
            ar& id_map_;
            ar& count_trophei_on_map_;
            ar& dog_by_id_;
            ar& trophei_by_id_;
        }

    private:
        std::uint64_t id_=0;
        std::string id_map_="";
        size_t count_trophei_on_map_=0;
        std::unordered_map<std::uint64_t, DogRepr> dog_by_id_ ;
        std::unordered_map<std::uint64_t, TropheiRepr> trophei_by_id_;
    };

    class PlayerRepr {
    public:
        PlayerRepr() = default;

        explicit PlayerRepr(const model::Player & player):
        id_map_(*player.GetSessionPtr()->GetIdMap())
        , id_dog_(*player.GetIdDog()){}

        [[nodiscard]] model::Player Restore(const model::Game& game)const;

        template <typename Archive>
        void serialize(Archive& ar, [[maybe_unused]] const unsigned version) {
            ar& id_map_;
            ar& id_dog_;
        }

    private:
        std::string id_map_ ;
        std::uint64_t id_dog_;
    };

    class PlayersRepr {
    public:
        PlayersRepr() = default;

        explicit PlayersRepr(model::Players& players){
            const auto& list_players = players.GetDequePlayer();
            for (auto it = list_players.begin(); it != list_players.end(); ++it) {
                players_.push_back(PlayerRepr{ *it });
            }    
            auto& token_by_dog = players.GetListTokenByDogId();
            for (auto it = token_by_dog.begin(); it != token_by_dog.end(); ++it) {
                token_by_id_dog_[*it->first] = *it->second;
            }
        }

        [[nodiscard]] void Restore(model::Game& game)const;

        template <typename Archive>
        void serialize(Archive& ar, [[maybe_unused]] const unsigned version) {
            ar& token_by_id_dog_;
            ar& players_;
        }

    private:
        std::unordered_map<std::uint64_t, std::string> token_by_id_dog_;
        std::deque<PlayerRepr> players_;   
    };

    class GameState {
    public:
        GameState() = default;

        explicit GameState(model::Game& game):
        players_game_(game.GetPlayersGame()){
            const auto& list_session = game.GetGameSessions();
            for (const auto &session : list_session) {
                sessions_[*session.first] = GameSessionRepr{ session.second };
            }
            counter_game_.id_dog_ = model::Dog::GetGlobalIdDog();
            counter_game_.id_session_ = model::GameSession::GetGlobalId();
            counter_game_.id_trophei_ = model::Trophei::GetGlobalIdTrophei();
        }

        void Restore(model::Game& game) const;

        template <typename Archive>
        void serialize(Archive& ar, [[maybe_unused]] const unsigned version) {
            ar& players_game_;
            ar& sessions_;
            ar& counter_game_;
        }

    private:
        PlayersRepr players_game_;
        std::unordered_map<std::string, GameSessionRepr> sessions_;
        model::CounterIdGame counter_game_;

   };

    class SerializationListener {
    public:

        SerializationListener()=delete;
        SerializationListener(const std::filesystem::path& state_path)
        : res_state_path_(state_path){ }
        void SetTimePeriodSave(std::chrono::milliseconds period) {
            period_update_ = period;
        }
        void Tick(std::chrono::milliseconds delta, model::Game &game);
        void SaveGame(model::Game& game);

    private:
        std::chrono::milliseconds period_update_ = 0ms;
        std::chrono::milliseconds time_since_save_ = 0ms;
        std::filesystem::path res_state_path_;
    };

}  // namespace serialization
