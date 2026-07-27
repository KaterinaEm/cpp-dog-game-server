#include "use_cases.h"

namespace use_case {
    using namespace player_domain;

    void UseCases::AddPlayer(const std::string& name, int score, int play_time_ms) {
        players_.Save(Player{ PlayerId::New(), name, score, play_time_ms });
    }

    std::vector<player_domain::InfoPlayer> UseCases::GetListPlayers(size_t start_index, size_t count_record)const {
        return players_.GetListPlayers(start_index, count_record);
    }
}