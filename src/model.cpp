#include "model.h"

#include <stdexcept>
#include <sstream>
#include <iomanip>
#include <algorithm>
#include <optional>
#include <chrono>
#include <unordered_set>


namespace model {
using namespace std::literals;

std::uint64_t Dog::global_id_dog_ = 0;
std::uint64_t Trophei::global_id_trophei_ = 0;
std::uint64_t GameSession::session_global_id_ = 0;

void Map::AddOffice(Office office) {
    if (warehouse_id_to_index_.contains(office.GetId())) {
        throw std::invalid_argument("Duplicate warehouse");
    }

    const size_t index = offices_.size();
    Office& o = offices_.emplace_back(std::move(office));
    try {
        warehouse_id_to_index_.emplace(o.GetId(), index);
    } catch (...) {
        // Удаляем офис из вектора, если не удалось вставить в unordered_map
        offices_.pop_back();
        throw;
    }
}

void Game::AddMap(Map map) {
    const size_t index = maps_.size();
    if (auto [it, inserted] = map_id_to_index_.emplace(map.GetId(), index); !inserted) {
        throw std::invalid_argument("Map with id "s + *map.GetId() + " already exists"s);
    } else {
        try {
            maps_.emplace_back(std::move(map));
        } catch (...) {
            map_id_to_index_.erase(it);
            throw;
        }
    }
}

Token PlayerTokens::GetToken() {
    auto part1 = generator1_();
    auto part2 = generator2_();
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    ss << std::setw(16) << part1;
    ss << std::setw(16) << part2;
    return Token{ ss.str() };
}

const Player& Players::AddPlayer(const SessionPtr session, DogPtr dog) {
    auto id_dog = dog->GetIdDog();
    auto id_map = session.get()->GetIdMap();
    auto it_player =players_.insert(players_.end(),{ session , std::move(dog)});
    player_by_id_dog_and_id_map_[{id_dog, id_map}] = &(*it_player);
    auto token_player = object_for_get_token_.GetToken();
    token_by_player_.emplace(id_dog, token_player);
    player_by_token_[token_player] = &(*it_player);
    return players_.back();
}

const Player* Players::FindByDogIdAndMapId(const Dog::Id& dog_id, const Map::Id& map_id)const {
    auto it = player_by_id_dog_and_id_map_.find({ dog_id,map_id });
    return it == player_by_id_dog_and_id_map_.end() ? nullptr : it->second;
}

const Player* Players::FindByToken(const Token& token_player)const {
    auto it = player_by_token_.find(token_player);
    return it == player_by_token_.end() ? nullptr : it->second;
}

Player* Players::FindByToken(const Token& token_player) {
    auto it = player_by_token_.find(token_player);
    return it == player_by_token_.end() ? nullptr : it->second;
}

const Token* Players::FindToken(const Player & player)const {
    auto id_dog = player.GetIdDog();
    auto it = token_by_player_.find(id_dog);
    return it == token_by_player_.end() ? nullptr : &it->second;
}

const Player& Game::AddPlayerInGame(const std::string& name_dog, Map::Id id_map, int count_trophei_on_the_map) {
    //ищем нужную сессию
    auto it = sessions_.find(id_map);
    if (it == sessions_.end()) {
        AddSession(id_map);
        sessions_[id_map]->SetCountTropheiOnTheMap(count_trophei_on_the_map);
    }
    auto map = FindMap(id_map);
    //добавляем в сессию пса
    std::pair<CoordDog, const Road*> dog_coord_and_ptr_road;
    if (random_state_player_) {
        dog_coord_and_ptr_road = map->GetRandomRoadsAndCoordDog();
    }
    else {
        dog_coord_and_ptr_road = map->GetStartRoadAndPoint();
    }
    auto dog_new = std::make_shared<Dog>(name_dog);
    dog_new->SetCoordDog(dog_coord_and_ptr_road.first);
    dog_new->SetCurrentlyRoad(dog_coord_and_ptr_road.second);
    sessions_[id_map].get()->AddDog(dog_new);
    //добавляем игрока и получаем токен
    return players_game_.AddPlayer(sessions_[id_map], dog_new);
}

void Game::AddSession(Map::Id id_map) {
    const Map* map = FindMap(id_map);
    sessions_[id_map]=std::make_shared<GameSession>(map);
}

const std::unordered_map <Dog::Id, DogPtr, DogIdHasher>& GameSession::GetListPlayers()const {
    return dogs_;
}

std::pair<CoordDog, const Road*> Map::GetRandomRoadsAndCoordDog()const{
    std::pair<CoordDog, const Road*> result;
    std::uniform_int_distribution<size_t> road_dist(0, roads_.size() - 1);
    size_t index = road_dist(gen_);
    result.first = roads_.at(index).GetRandomPoint();
    result.second = &roads_.at(index);
    return result;   
}

CoordDog Road::GetRandomPoint()const {
    CoordDog res;
    if (IsVertical()) {
        res.x = start_.x;
        std::uniform_int_distribution<Dimension>coord_y(std::min(start_.y, end_.y),
            std::max(start_.y, end_.y));
        res.y = coord_y(gen_);
        return res;
    }
    res.y = start_.y;
    std::uniform_int_distribution<Dimension>coord_x(std::min(start_.x, end_.x),
        std::max(start_.x, end_.x));
    res.x = coord_x(gen_);
    return res;
}

void GameSession::TransormGameState(std::chrono::milliseconds time, loot_gen::LootGenerator& loot_gen, const tropheies::TropheiesOnTheMaps& tropheies) {   
    auto count_new_trophei = loot_gen.Generate(time, static_cast<unsigned int>(GetCountTropheiOnTheMap()), static_cast<unsigned int>(GetCountDogsOnTheMap()));
    AddTropheiOnMap(count_new_trophei, tropheies);
    std::vector < std::pair<DogPtr, CoordDog>> list_dogs={};
    double delta_time = static_cast<double>(time.count()) /COUNT_MILLISECOND_PER_SECOND;
    for (auto it = dogs_.begin(); it != dogs_.end(); ++it) {
        auto start_coord_dog = it->second->GetCoordDog();
        auto speed_dog = it->second->GetSpeedDog();
        auto road = it->second->GetCurrentlyRoad();
        bool moved = false;
        list_dogs.push_back({ it->second, start_coord_dog });
        CoordDog end_coord = { start_coord_dog.x + speed_dog.vx * delta_time,
                             start_coord_dog.y + speed_dog.vy * delta_time };
        CoordDog end_coord_res1=end_coord;
        if (road->CheckContainPoint(end_coord)) {
            it->second->SetCoordDog(end_coord);
            moved = true;
            continue;
        }
        else {
           end_coord_res1 = road->FindNearestPoint(start_coord_dog, end_coord);
        }
        if (road->IsHorizontal()) {
            const auto & list_road = map_->GetVerticalRoadByCoord(start_coord_dog.x);
            moved = FindEndCoord(list_road, it->second, start_coord_dog, end_coord, end_coord_res1);     
        }
        else {
            const auto & list_road = map_->GetHorizontalRoadByCoord(start_coord_dog.y);
            moved = FindEndCoord(list_road, it->second, start_coord_dog, end_coord, end_coord_res1);
        }
        if (!moved) {
            it->second->SetCoordDog(road->FindNearestPoint(start_coord_dog, end_coord));
            it->second->SetSpeedDog({ 0.0, 0.0 });
            continue;
        }
    }

    std::vector<TropheiPtr> list_trophei;
    for (auto it = trophei_on_the_map_.begin(); it != trophei_on_the_map_.end(); ++it) {
        list_trophei.push_back(it->second);
    }
    UpdateColissionGame(map_->GetOffices(), list_trophei, list_dogs);
    UpdateTimeInGameDog(time);
}

bool Road::CheckContainPoint(const CoordDog point) const {
    if (IsHorizontal()) {
        return point.y >= start_.y - HALF_WIDTH_ROAD &&
            point.y <= start_.y + HALF_WIDTH_ROAD &&
            point.x >= std::min(start_.x, end_.x) - HALF_WIDTH_ROAD &&
            point.x <= std::max(start_.x, end_.x) + HALF_WIDTH_ROAD;
    }
    if (IsVertical()) {
        return point.x >= start_.x - HALF_WIDTH_ROAD &&
            point.x <= start_.x + HALF_WIDTH_ROAD &&
            point.y >= std::min(start_.y, end_.y) - HALF_WIDTH_ROAD &&
            point.y <= std::max(start_.y, end_.y) + HALF_WIDTH_ROAD;
    }
}

CoordDog Road::FindNearestPoint(const CoordDog start, const CoordDog end) const {
    if (IsHorizontal()) {
        RealDimension y_min = start_.y - HALF_WIDTH_ROAD;
        RealDimension y_max = start_.y + HALF_WIDTH_ROAD;

        RealDimension x_min = std::min(start_.x, end_.x) - HALF_WIDTH_ROAD;
        RealDimension x_max = std::max(start_.x, end_.x)+HALF_WIDTH_ROAD;

        return {
            std::clamp(end.x, x_min, x_max),
            std::clamp(end.y, y_min, y_max)
        };
    }

    if (IsVertical()) {
        RealDimension x_min = start_.x - HALF_WIDTH_ROAD;
        RealDimension x_max = start_.x + HALF_WIDTH_ROAD;

        RealDimension y_min = std::min(start_.y, end_.y) - HALF_WIDTH_ROAD;
        RealDimension y_max = std::max(start_.y, end_.y) + HALF_WIDTH_ROAD;

        return {
            std::clamp(end.x, x_min, x_max),
            std::clamp(end.y, y_min, y_max)
        };
    }

   return start;
}

const std::vector<Road>& Map::GetVerticalRoadByCoord(Coord x)const {
    static const std::vector<Road> empty{};
    auto it = vertical_roads_.find(x);
    return it == vertical_roads_.end() ? empty : it->second;
}

const std::vector<Road>& Map::GetHorizontalRoadByCoord(Coord y)const {
    static const std::vector<Road> emty{};
    auto it = horizontal_roads_.find(y);
    return it == horizontal_roads_.end() ? emty : it->second;
}

bool GameSession::FindEndCoord(const std::vector<Road>& roads,DogPtr dog,const CoordDog& start, const CoordDog& end, const CoordDog& end_coord_res1)const {
    if (!roads.empty()) {
        for (const auto& r :roads) {
            if (r.CheckContainPoint(start)) {
                if (r.CheckContainPoint(end)) {
                    dog->SetCurrentlyRoad(&r);
                    dog->SetCoordDog(end);
                    return true;
                }
                else {
                    CoordDog end_coord_res2 = r.FindNearestPoint(start, end);
                    if (DistanceSquared(end, end_coord_res1) < DistanceSquared(end, end_coord_res2)) {
                        dog->SetCoordDog(end_coord_res1);
                    }
                    else {
                        dog->SetCurrentlyRoad(&r);
                        dog->SetCoordDog(end_coord_res2);
                    }
                   
                    dog->SetSpeedDog({ 0.0, 0.0 });
                    return true;
                }
            }
        }
    }
    return false;
}

void GameSession::AddTropheiOnMap(size_t count_add_trophei, const tropheies::TropheiesOnTheMaps& tropheies) {
    if (count_add_trophei == 0 || count_type_trophei_map_ == 0) {
     return;
 }
    const auto& list_trophei_currently_map = tropheies.GetListTropheiInTheMap(map_->GetId());
    for (int i = 0; i < count_add_trophei; ++i) {
        std::uniform_int_distribution<int> id_trophei(0, count_type_trophei_map_ - 1);
        int id_res = id_trophei(gen_);
        auto random_pos = map_->GetRandomRoadsAndCoordDog();
        CoordTrophei pos = { random_pos.first.x, random_pos.first.y };

        auto trophei_currently = std::find_if(list_trophei_currently_map.begin(), list_trophei_currently_map.end(), [id_res](const tropheies::Trophei& tr) {
            return tr.id == id_res;
            });

        std::int64_t weight = trophei_currently != list_trophei_currently_map.end() ? trophei_currently->weight : 0;
        auto new_trophei = std::make_shared<Trophei>(id_res,pos, weight);
        trophei_on_the_map_[new_trophei->GetIdTrophei()] = new_trophei;
    }
}

void GameSession::UpdateColissionGame(const std::vector<Office>& base, const std::vector<TropheiPtr>& tropheies, const std::vector<std::pair<DogPtr, CoordDog>>& dogs) {
    collision_detector::ItemGathererProviderRelease provider;
    std::unordered_map<size_t, const Office*> list_office;
    std::unordered_map<size_t, TropheiPtr> trophei_list;
    std::unordered_map<size_t, DogPtr> dogs_list;

    for (const auto& office : base) {
        geom::Point2D pos = { static_cast<double>(office.GetPosition().x), static_cast<double>(office.GetPosition().y) };
        size_t index =provider.AddItems({ pos, HALF_WIDTH_BASE });
        list_office[index] = &office;
    }

    for (const auto trophei : tropheies) {
        geom::Point2D pos = { trophei->GetPosTrophei().x, trophei->GetPosTrophei().y };
        size_t index = provider.AddItems({ pos, WIDTH_TROPHEI });
        trophei_list[index] = trophei;
    }

    for (const auto dog : dogs) {
        geom::Point2D start_pos = { dog.second.x, dog.second.y };
        geom::Point2D end_pos = { dog.first->GetCoordDog().x, dog.first->GetCoordDog().y };
        size_t index = provider.AddGatherers({ start_pos,end_pos, HALF_WIDTH_PLAYER });
        dogs_list[index] = dog.first;
    }
    GetListEvent(list_office, trophei_list, dogs_list, provider);

}

void GameSession::GetListEvent(const std::unordered_map<size_t, const Office*>& bases, const  std::unordered_map<size_t, TropheiPtr>& trophei_list
    , std::unordered_map<size_t, DogPtr>& dogs_list, const collision_detector::ItemGathererProviderRelease& provider) {
    auto list_events = collision_detector::FindGatherEvents(provider);
    auto max_count_trophei_bag = map_->GetBagCapacity();
    std::unordered_set<Trophei::Id, TropheiIdHasher> list_block_trophei;

    for (const auto& event : list_events) {
        auto it_dog = dogs_list.find(event.gatherer_id);
        if (it_dog == dogs_list.end()) {
            throw std::invalid_argument("Error Gatherer id!");
        }

        if (it_dog->second->GetCountTropheiOnTheBag() >= max_count_trophei_bag) {
            continue;
        }

        auto it_base = bases.find(event.item_id);
        if (it_base != bases.end()) {
            auto list_trophei_dog = it_dog->second->GetListTropheiOntheBag();
            for (const auto tr : list_trophei_dog) {
                it_dog->second->AddRaiting(tr->GetWeight());
            }
            it_dog->second->ClearBag();
            continue;
        }

        auto it_trophei = trophei_list.find(event.item_id);
        if (it_trophei == trophei_list.end()) {
            throw std::invalid_argument("Error Items id!");
        }

        if (list_block_trophei.contains(it_trophei->second->GetIdTrophei())) {
            continue;
        }

        list_block_trophei.insert(it_trophei->second->GetIdTrophei());
        it_dog->second->AddTropheiOntheBag(it_trophei->second);
        continue;
    }
    DeleteTropheiOnTheMap(list_block_trophei);
}

void GameSession::DeleteTropheiOnTheMap(const  std::unordered_set<Trophei::Id, TropheiIdHasher>& list_trophei) {
    for (auto it = list_trophei.begin(); it != list_trophei.end(); ++it) {
        auto it_find_trophei = trophei_on_the_map_.find(*it);
        if (it_find_trophei == trophei_on_the_map_.end()) {
            continue;
        }
        trophei_on_the_map_.erase(it_find_trophei);
    }
}


void GameSession::AddDog(Dog::Id id_dog, DogPtr dog) {
    auto it = dogs_.find(id_dog);
    if (it != dogs_.end()) {
        throw std::invalid_argument("Error add dog Game Session!");
    }
    dogs_[id_dog] = dog;
}

void GameSession::AddTrophei(Trophei::Id id_trophei, TropheiPtr trophei) {
    auto it = trophei_on_the_map_.find(id_trophei);
    if (it != trophei_on_the_map_.end()) {
        throw std::invalid_argument("Error add trophei Game Session!");
    }
    trophei_on_the_map_[id_trophei] = trophei;
}

DogPtr GameSession::GetDogById(Dog::Id id)const {
    auto it = dogs_.find(id);
    return it == dogs_.end() ? nullptr : it->second;
}

SessionPtr Game::GetGameSessiaByIdMap(Map::Id id) const {
    auto it = sessions_.find(id);
    return it == sessions_.end() ? nullptr : it->second;
}

void Players::AddPlayer(Player player, Token token) {
    players_.push_back(player);
    auto id_dog = player.GetIdDog();
    auto id_map = player.GetSessionPtr()->GetIdMap();
    auto it_check_1 = player_by_id_dog_and_id_map_.find({ id_dog, id_map });
    if (it_check_1 != player_by_id_dog_and_id_map_.end()) {
        throw std::invalid_argument("Error Add Player! Check_1");
    }
    player_by_id_dog_and_id_map_[{id_dog, id_map}] = &players_.back();
    auto it_check_2 = player_by_token_.find(token);
    if (it_check_2 != player_by_token_.end()) {
        throw std::invalid_argument("Error Add Player! Check_2");
    }
    player_by_token_[token] = &players_.back();
    auto it_check_3 = token_by_player_.find(id_dog);
    if (it_check_3 != token_by_player_.end()) {
        throw std::invalid_argument("Error Add Player! Check_3");
    }
    player_by_token_.emplace(token, &players_.back());
}

void Game::AddSessionGame(SessionPtr session) {
    auto it = sessions_.find(session->GetIdMap());
    if (it != sessions_.end()) {
        throw std::invalid_argument("Error Add Session!");
    }
    sessions_[session->GetIdMap()] = session;
}

void Dog::SetSpeedDog(SpeedDog speed_dog) {
    CheckStopPlayer(speed_dog);
    speed_dog_ = speed_dog;
}

void Dog::CheckStopPlayer(const SpeedDog& speed) {
    if (IsStopped() && speed.vx == 0 && speed.vy == 0) {
        return;
    }
    if (IsStopped() && (speed.vx != 0 || speed.vy != 0)) {
        return;
    }
    if (!IsStopped() && speed.vx == 0 && speed.vy == 0) {
        time_stop_player_ = time_start_play_;
        return;
    }
}

void Players::CheckTimeActivePlayer(std::vector<InfoRemovePlayer>& list_players, std::chrono::milliseconds time_delete) {
    for (auto it = players_.begin(); it != players_.end();) {
        if (!it->GetStateStop()) {
            ++it;
            continue;     
       }
        auto time_stop = it->GetTimeInGame() - it->GetTimeStop();
        if (time_stop < time_delete) {
            ++it;
            continue;
        }
        list_players.push_back({ it->GetNameDog(), it->GetRatingPlayer(), static_cast<int>(it->GetTimeInGame().count())});
        DeletePlayer(*it);
        it = players_.erase(it);    
    }
}

void Players::DeletePlayer(const Player& player) {
    auto it1 = player_by_id_dog_and_id_map_.find({ player.GetIdDog(), player.GetMapId() });
    if (it1 != player_by_id_dog_and_id_map_.end()) {
        player_by_id_dog_and_id_map_.erase(it1);
    }

    auto token = FindToken(player);
    if (token != nullptr) {
        auto it = player_by_token_.find(*token);
        if (it != player_by_token_.end()) {
            player_by_token_.erase(it);
        }
        list_delete_player_.insert(*token);
    }

    auto it2 = token_by_player_.find(player.GetIdDog());
    if (it2 != token_by_player_.end()) {
        token_by_player_.erase(it2);
    }
    auto game_session = player.GetGameSession();
    game_session->DeleteDog(player.GetIdDog());
}

std::vector<InfoRemovePlayer>Game::CheckTimeActivePlayer() {
    std::vector<InfoRemovePlayer> result;
    players_game_.CheckTimeActivePlayer(result, time_remove_player_);
    return result;
}

void GameSession::UpdateTimeInGameDog(std::chrono::milliseconds time) {
    for (auto dog : dogs_) {
        dog.second->AddTimeGame(time);
    }
}

void GameSession::DeleteDog(Dog::Id id_dog) {
    auto it = dogs_.find(id_dog);
    if (it != dogs_.end()) {
        dogs_.erase(it);
    }
}

bool Players::CheckDeletePlayer(const Token& token)const {
    auto it = list_delete_player_.find(token);
    return it != list_delete_player_.end();
}
}  // namespace model
