#pragma once
#include <pqxx/connection>
#include <pqxx/transaction>
#include <pqxx/zview.hxx>
#include <utility>
#include <pqxx/pqxx>
#include "postgre.h"
#include "use_cases.h"
#include "connection_pool.h"
#include <vector>


namespace servise {
   

    class DataBaseServise {
    public:
        DataBaseServise(connection_pool::ConnectionPool& connection_pool)
            :connection_pool_(connection_pool)
            , db_(connection_pool_)
            , use_cases_{db_.GetPlayers()} {
        }
        
        std::vector<player_domain::InfoPlayer> GetListPlayers(size_t start_inex, size_t count_record)const;
        void AddPlayer(const std::string& name, int score, int play_time_ms);

    private:
        connection_pool::ConnectionPool& connection_pool_;
        postgre::DataBase db_;
        use_case::UseCases use_cases_;
    };
}