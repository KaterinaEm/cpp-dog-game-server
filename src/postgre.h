#pragma once
#include <pqxx/connection>
#include <pqxx/transaction>
#include "connection_pool.h"
#include "player_pstgre.h"
#include <string_view>

namespace postgre {
    using namespace std::literals;
    const static int LIMIT = 100;
    struct StrokeLiterals {
        constexpr static std::string_view NAME = "name"sv;
        constexpr static std::string_view SCORE = "score"sv;
        constexpr static std::string_view PLAY_TIME_MS = "play_time_ms"sv;
    };
   
    class PlayerRepositoryImpl : public player_domain::PlayerRepository {
    public:

        explicit PlayerRepositoryImpl(connection_pool::ConnectionPool& connection_pool)
            : connection_pool_(connection_pool) {
        }
        void Save(const player_domain::Player& player)override;
        std::vector<player_domain::InfoPlayer> GetListPlayers(size_t start_inex, size_t count_record)const override;


    private:
        connection_pool::ConnectionPool& connection_pool_;
    };


    class DataBase {
    public:
        explicit DataBase(connection_pool::ConnectionPool& connection_pool)
            : connection_pool_(connection_pool){}

        PlayerRepositoryImpl& GetPlayers() {
            return players_;
        }

    private:
        connection_pool::ConnectionPool& connection_pool_;
        PlayerRepositoryImpl players_{ connection_pool_ };
    };
}