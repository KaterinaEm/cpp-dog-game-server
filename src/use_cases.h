#pragma once
#include "player_pstgre.h"
#include <string>

namespace use_case {
    

    class UseCases {
    public:

        explicit UseCases(player_domain::PlayerRepository& players) :players_(players) {}
        void AddPlayer(const std::string& name, int score, int play_time_ms);
        std::vector<player_domain::InfoPlayer> GetListPlayers(size_t start_inex, size_t count_record)const;


    private:
        player_domain::PlayerRepository& players_;
    };
}