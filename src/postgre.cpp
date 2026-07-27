#include "postgre.h"
#include <pqxx/zview.hxx>
#include <utility>
#include <pqxx/pqxx>
#include <algorithm>

namespace postgre {
    using namespace std::literals;
    using pqxx::operator"" _zv;

    void PlayerRepositoryImpl::Save(const player_domain::Player& player) {
        auto conn = connection_pool_.GetConnection();
        pqxx::work work(*conn);
        auto query_text = R"sql(INSERT INTO retired_players (id, name, score, play_time_ms) VALUES ($1, $2, $3, $4);)sql"_zv;
        work.exec_params(query_text, player.GetId().ToString(), player.GetName(), player.GetScore(), player.GetPayTimeMs());
        work.commit();
    }

    std::vector<player_domain::InfoPlayer> PlayerRepositoryImpl::GetListPlayers(size_t start_index, size_t count_record)const {
        auto conn = connection_pool_.GetConnection();
        pqxx::read_transaction r(*conn);
        auto query_text = R"sql(SELECT name, score, play_time_ms FROM retired_players
        ORDER BY score DESC,
        play_time_ms ASC,
        name ASC 
        OFFSET $1
        LIMIT $2 ;)sql"_zv;
        auto res = r.exec_params(query_text, static_cast<int>(start_index),static_cast<int>(count_record));

        std::vector<player_domain::InfoPlayer> result{};
        for (const auto& player : res) {
            player_domain::InfoPlayer player_res;
            player_res.name = player[std::string(StrokeLiterals::NAME)].as<std::string>();
            player_res.score = player[std::string(StrokeLiterals::SCORE)].as<int>();
            player_res.play_time_ms= player[std::string(StrokeLiterals::PLAY_TIME_MS)].as<int>();
            result.push_back(player_res);
        }
        return result;
    }

}