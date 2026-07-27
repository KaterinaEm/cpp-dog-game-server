#pragma once
#include "util/tagged_uuid.h"
#include <string>
#include <vector>


namespace player_domain {

    namespace detail{

    struct PLayerTag {};

    }

    using PlayerId = util_pstgre::TaggedUUID<detail::PLayerTag>;

    struct InfoPlayer {
        std::string name;
        int score;
        int play_time_ms;
    };

    class Player {
    public:
        Player(PlayerId id, std::string name, int score, int play_time_ms)
         :id_(id)
        ,name_(name)
        ,score_(score)
        , play_time_ms_(play_time_ms){}

        const PlayerId& GetId()const {
            return id_;
        }

        const std::string& GetName() const {
            return name_;
        }

        int GetScore()const {
            return score_;
        }

        int GetPayTimeMs()const {
            return play_time_ms_;
        }

    private:
        PlayerId id_;
        std::string name_;
        int score_;
        int play_time_ms_;
    };



    class PlayerRepository {
    public:
        virtual void Save(const Player& player) = 0;
        virtual std::vector<InfoPlayer> GetListPlayers(size_t start_inex, size_t count_record)const=0;
    protected:
        ~PlayerRepository() = default;
    };
}