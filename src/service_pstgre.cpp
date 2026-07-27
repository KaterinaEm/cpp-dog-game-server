#include "service_pstgre.h"

namespace servise {

    std::vector<player_domain::InfoPlayer> DataBaseServise::GetListPlayers(size_t start_index, size_t count_record)const {
        return use_cases_.GetListPlayers(start_index, count_record);
    }

    void DataBaseServise::AddPlayer(const std::string& name, int score, int play_time_ms) {
        use_cases_.AddPlayer(name, score, play_time_ms);
    }

}