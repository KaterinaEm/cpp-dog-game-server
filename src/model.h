#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include <memory>
#include <random>
#include <list>
#include <utility>
#include <functional>
#include "tagged.h"
#include "loot_generator.h"
#include "collision_detector.h"
#include <unordered_set>
#include <optional>
#include <unordered_set>

namespace tropheies {
    class TropheiesOnTheMaps;
 }

namespace model {

using namespace std::literals;

class GameSession;
using Dimension = int;
using Coord = Dimension;
using RealDimension = double;
class Dog;
class Trophei;
using DogPtr = std::shared_ptr<Dog>;
using TropheiPtr = std::shared_ptr<Trophei>;
using SessionPtr = std::shared_ptr<GameSession>;
using SpeedOnMap = RealDimension;
using BagCapacity = int;
class Map;
static const RealDimension WIDTH_ROAD = 0.8;
static const RealDimension HALF_WIDTH_ROAD = WIDTH_ROAD / 2;
static const RealDimension WIDTH_BASE = 0.5;
static const RealDimension HALF_WIDTH_BASE = WIDTH_BASE / 2;
static const RealDimension WIDTH_PLAYER = 0.6;
static const RealDimension HALF_WIDTH_PLAYER = WIDTH_PLAYER / 2;
static const RealDimension WIDTH_TROPHEI = 0.0;
static const double COUNT_MILLISECOND_PER_SECOND =1000.0;
static const std::chrono::milliseconds DEFAULT_TIME_REMOVE_PLAYER = 60000ms;

struct InfoRemovePlayer {
    std::string name;
    int score;
    int play_time_ms;
};

namespace detail {
    struct TokenTag {};
}

using Token = util::Tagged<std::string, detail::TokenTag>;

struct Point {
    Coord x, y;
};

inline bool operator ==(const Point& p1, const Point& p2) {
    return p1.x == p2.x && p1.y == p2.y;
}

struct CoordDog {
    RealDimension x, y;
};

struct CoordTrophei {
    RealDimension x, y;
};


struct SpeedDog {
    RealDimension vx, vy;
};

enum DirectionInSpace {
    NORTH,
    SOUTH,
    WEST,
    EAST
};

struct Size {
    Dimension width, height;
};

struct Rectangle {
    Point position;
    Size size;
};

struct Offset {
    Dimension dx, dy;
};

class Road {
    struct HorizontalTag {
        explicit HorizontalTag() = default;
    };

    struct VerticalTag {
        explicit VerticalTag() = default;
    };

public:
    constexpr static HorizontalTag HORIZONTAL{};
    constexpr static VerticalTag VERTICAL{};

    Road(HorizontalTag, Point start, Coord end_x) noexcept
        : start_{start}
        , end_{end_x, start.y} {
    }

    Road(VerticalTag, Point start, Coord end_y) noexcept
        : start_{start}
        , end_{start.x, end_y} {
    }

    bool IsHorizontal() const noexcept {
        return start_.y == end_.y;
    }

    bool IsVertical() const noexcept {
        return start_.x == end_.x;
    }

    Point GetStart() const noexcept {
        return start_;
    }

    Point GetEnd() const noexcept {
        return end_;
    }

    CoordDog GetRandomPoint()const;

    CoordDog GetStartPoint()const {
        return { static_cast<RealDimension>(start_.x), static_cast<RealDimension>(start_.y) };
    }

    bool CheckContainPoint(const CoordDog point) const;

    CoordDog FindNearestPoint(const CoordDog start,const CoordDog end) const;

private:
    Point start_;
    Point end_;
    mutable std::mt19937_64 gen_{ std::random_device{}() };
};

class Building {
public:
    explicit Building(Rectangle bounds) noexcept
        : bounds_{bounds} {
    }

    const Rectangle& GetBounds() const noexcept {
        return bounds_;
    }

private:
    Rectangle bounds_;
};

class Office {
public:
    using Id = util::Tagged<std::string, Office>;

    Office(Id id, Point position, Offset offset) noexcept
        : id_{std::move(id)}
        , position_{position}
        , offset_{offset} {
    }

    const Id& GetId() const noexcept {
        return id_;
    }

    Point GetPosition() const noexcept {
        return position_;
    }

    Offset GetOffset() const noexcept {
        return offset_;
    }

private:
    Id id_;
    Point position_;
    Offset offset_;
};

class Map {
public:
    using Id = util::Tagged<std::string, Map>;
    using Roads = std::vector<Road>;
    using Buildings = std::vector<Building>;
    using Offices = std::vector<Office>;

    Map(Id id, std::string name) noexcept
        : id_(std::move(id))
        , name_(std::move(name)) {
    }

    const Id& GetId() const noexcept {
        return id_;
    }

    const std::string& GetName() const noexcept {
        return name_;
    }

    const Buildings& GetBuildings() const noexcept {
        return buildings_;
    }

    const Roads& GetRoads() const noexcept {
        return roads_;
    }

    const Offices& GetOffices() const noexcept {
        return offices_;
    }

    void AddRoad(const Road& road) {
        roads_.emplace_back(road);
        if (road.IsVertical()) {
            vertical_roads_[road.GetStart().x].push_back(road);
            return;
        }
        if (road.IsHorizontal()) {
            horizontal_roads_[road.GetStart().y].push_back(road);
            return;
        }
    }

    void AddBuilding(const Building& building) {
        buildings_.emplace_back(building);
    }

    void AddOffice(Office office);

    std::pair<CoordDog, const Road*> GetRandomRoadsAndCoordDog()const;

    std::pair<CoordDog, const Road*> GetStartRoadAndPoint()const {
        return { roads_.at(0).GetStartPoint(), &roads_.at(0)};
    }

    void SetSpeedOnMap(SpeedOnMap speed) {
        speed_on_map_ = speed;
    }

    SpeedOnMap GetSpeedOnMap()const {
        return speed_on_map_;
    }

    const std::vector<Road>& GetVerticalRoadByCoord(Coord x)const;

    const std::vector<Road>& GetHorizontalRoadByCoord(Coord y)const;

    void SetBagCapacity(BagCapacity value) {
        capacity_bag_on_map_ = value;
    }

    BagCapacity GetBagCapacity()const {
        return capacity_bag_on_map_;
    }

private:
    using OfficeIdToIndex = std::unordered_map<Office::Id, size_t, util::TaggedHasher<Office::Id>>;

    mutable std::mt19937_64 gen_{ std::random_device{}()};
    Id id_;
    std::string name_;
    Roads roads_;
    Buildings buildings_;
    OfficeIdToIndex warehouse_id_to_index_;
    Offices offices_;
    SpeedOnMap speed_on_map_ = 1;
    BagCapacity capacity_bag_on_map_ = 3;
    std::unordered_map < Coord, std::vector<Road>> horizontal_roads_;
    std::unordered_map < Coord, std::vector<Road>> vertical_roads_;
};

class Trophei {
public:
    using Id = util::Tagged<std::uint64_t, Trophei>;
    Trophei(int type_trophei, CoordTrophei coord_trophei, std::int64_t weight)
        :id_trophei_(global_id_trophei_++)
        , id_type_trophei_(type_trophei)
        , pos_(coord_trophei)
        ,weight_(weight){
    }

    Id GetIdTrophei()const {
        return id_trophei_;
    }

    int GetTypeTrohei()const {
        return id_type_trophei_;
    }
 
    CoordTrophei GetPosTrophei()const {
        return pos_;
    }

    std::int64_t GetWeight()const {
        return weight_;
    }

    void SetIdTophei(Id id) {
        id_trophei_ = id;
    }

    static std::uint64_t GetGlobalIdTrophei() {
        return global_id_trophei_;
    }

    static void SetGlobalIdTrophei(std::uint64_t id) {
        global_id_trophei_ = id;
    }

private:
    static std::uint64_t global_id_trophei_;
    Id id_trophei_;
    int id_type_trophei_;
    std::int64_t weight_;
    CoordTrophei pos_;
};

class Dog {
public:
    using Id = util::Tagged<std::uint64_t, Dog>;

    Dog(const std::string& name_dog):
    name_dog_(name_dog)
   , id_dog_{ global_id_dog_++ } {
    }

    Id GetIdDog() const {
        return id_dog_;
    }

    void SetIdDog(Id id) {
        id_dog_ = id;
    }

    const std::string& GetNameDog()const {
        return name_dog_;
    }

    const SpeedDog GetSpeedDog()const {
        return speed_dog_;
    }

    const CoordDog GetCoordDog()const {
        return coordinate_dog_on_map_;
    }

    const DirectionInSpace GetDirectionInSpace()const {
        return  direction_in_space_dog_;
    }

    void SetDirectionInSpace(DirectionInSpace direction) {
        direction_in_space_dog_ = direction;
    }

    void SetSpeedDog(SpeedDog speed_dog);

    void SetCurrentlyRoad(const Road* road) {
        currently_road_ = road;
    }

    const Road* GetCurrentlyRoad()const {
        return  currently_road_;
    }

    void SetCoordDog(CoordDog coordinate_dog) {
        coordinate_dog_on_map_ = coordinate_dog;
    }

    BagCapacity GetCountTropheiOnTheBag()const {
        return static_cast<BagCapacity>(bag_tropheies_.size());
    }
    void AddTropheiOntheBag(TropheiPtr trophei) {
        bag_tropheies_.push_back(trophei);
    }

    void ClearBag() {
        bag_tropheies_.clear();
    }

    const std::vector<TropheiPtr>& GetListTropheiOntheBag()const {
        return bag_tropheies_;
    }

    void AddRaiting(std::int64_t weight) {
        raiting_ +=weight;
    }

    std::uint64_t GetRatingPlayer()const {
        return raiting_;
    }

    void SetRaitingPlayer(std::uint64_t raiting) {
        raiting_ = raiting;
    }

    static std::uint64_t GetGlobalIdDog() {
        return global_id_dog_;
    }
    static void SetGlobalIdDog(std::uint64_t id) {
        global_id_dog_ = id;
    }

    void AddTimeGame(std::chrono::milliseconds delta) {
        time_start_play_ += delta;
    }

    std::chrono::milliseconds GetTimeInGame()const {
        return time_start_play_;
    }

    std::chrono::milliseconds GetTimeStop() const {
        return time_stop_player_;
    }


    bool IsStopped() const {
        return speed_dog_.vx == 0 && speed_dog_.vy == 0;
    }

private:
    static std::uint64_t global_id_dog_;
    std::string name_dog_;
    CoordDog coordinate_dog_on_map_ = { 0,0 };
    Id id_dog_;
    SpeedDog speed_dog_{ 0,0 };
    DirectionInSpace direction_in_space_dog_{ DirectionInSpace::NORTH };
    const Road* currently_road_ = nullptr;
    std::vector<TropheiPtr> bag_tropheies_;
    std::uint64_t raiting_ = 0;
    std::chrono::milliseconds time_start_play_=0ms;
    std::chrono::milliseconds time_stop_player_=0ms;
    void CheckStopPlayer(const SpeedDog &speed);
};


using DogIdHasher = util::TaggedHasher<Dog::Id>;
using TropheiIdHasher = util::TaggedHasher<Trophei::Id>;


class GameSession {
public:
    using Id = util::Tagged<std::uint64_t, GameSession>;
    GameSession(const Map* map)
        : map_(map)
        , id_(session_global_id_++) {
    }

    const Map::Id& GetIdMap()const {
        return map_->GetId();
    }

    bool AddDog(DogPtr dog) {
        auto it = dogs_.find(dog->GetIdDog());
        if (it != dogs_.end()) {
            return false;
        }
        dogs_[dog->GetIdDog()] = dog;
        return true;
    }

    const std::unordered_map <Dog::Id, DogPtr, DogIdHasher>& GetListPlayers()const;

    SpeedOnMap GetSpeedOnMap()const {
        return map_->GetSpeedOnMap();
    }

    void TransormGameState(std::chrono::milliseconds time, loot_gen::LootGenerator& loot_gen, const tropheies::TropheiesOnTheMaps& tropheies);

    void AddTropheiOnMap(size_t count_add_trophei, const tropheies::TropheiesOnTheMaps& tropheies);

    void SetCountTropheiOnTheMap(int count) {
        count_type_trophei_map_ = count;
    }

    size_t GetCountTropheiOnTheMap()const {
        return trophei_on_the_map_.size();
    }

    size_t GetCountDogsOnTheMap()const {
        return dogs_.size();
    }

    const std::unordered_map<Trophei::Id, TropheiPtr, TropheiIdHasher>& GetListTropheiOnTheMap()const {
        return trophei_on_the_map_;
    }

    Id GetId()const {
        return id_;
    }

    void SetId(Id id) {
        id_ = id;
    }

    static std::uint64_t GetGlobalId() {
        return session_global_id_;
    }

    void AddDog(Dog::Id id_dog, DogPtr dog);

    void AddTrophei(Trophei::Id id_trophei, TropheiPtr trophei);

    DogPtr GetDogById(Dog::Id id)const;

    static void SetGlobalId(std::uint64_t id) {
        session_global_id_ = id;
    }

    void DeleteDog(Dog::Id id_dog);

private:
    static std::uint64_t session_global_id_;
    Id id_;
    RealDimension DistanceSquared(const CoordDog& a, const CoordDog& b) const {
        RealDimension dx = a.x - b.x;
        RealDimension dy = a.y - b.y;
        return dx * dx + dy * dy;
    }

    bool FindEndCoord(const std::vector<Road>& roads, DogPtr dog, const CoordDog& start, const CoordDog& end, const CoordDog& end_coord_res1)const;

    const Map* map_;

    std::unordered_map <Dog::Id, DogPtr, DogIdHasher> dogs_;
    std::unordered_map<Trophei::Id, TropheiPtr, TropheiIdHasher>  trophei_on_the_map_;
    int count_type_trophei_map_ = 0;
    mutable std::mt19937_64 gen_{ std::random_device{}() };

    void UpdateColissionGame(const std::vector<Office>& base, const std::vector<TropheiPtr>& tropheies, const std::vector<std::pair<DogPtr, CoordDog>>& dogs);
    void GetListEvent(const std::unordered_map<size_t, const Office*>& bases, const  std::unordered_map<size_t, TropheiPtr>& trophei_list
        , std::unordered_map<size_t, DogPtr>& dogs_list, const collision_detector::ItemGathererProviderRelease& provider);
    void DeleteTropheiOnTheMap(const  std::unordered_set<Trophei::Id, TropheiIdHasher>& list_trophei);
    void UpdateTimeInGameDog(std::chrono::milliseconds time);
};

class Player {
public:
    Player(SessionPtr session, DogPtr dog) :
        session_(session)
        , dog_(dog) {
    }
    const Dog::Id GetIdDog()const {
        return dog_->GetIdDog();
    }
    const SessionPtr GetSessionPtr()const {
        return session_;
    }
    void SetDirectionInSpace(DirectionInSpace direction) {
        dog_->SetDirectionInSpace(direction);
    }

    void SetSpeedDog(SpeedDog speed_dog) {
        dog_->SetSpeedDog(speed_dog);
    }
    std::chrono::milliseconds GetTimeInGame()const {
        return dog_->GetTimeInGame();
    }

    std::chrono::milliseconds GetTimeStop() const {
        return dog_->GetTimeStop();
    }

    bool GetStateStop()const {
        return dog_->IsStopped();
    }

    const std::string& GetNameDog()const {
        return dog_->GetNameDog();
    }

    int GetRatingPlayer() const {
        return dog_->GetRatingPlayer();
    }

    Map::Id GetMapId()const {
        return session_->GetIdMap();
    }

    SessionPtr GetGameSession()const {
        return session_;
    }

private:
    SessionPtr session_;
    DogPtr dog_;
};

struct HashPlayerGameData {
public:
    size_t operator()(const std::pair <const Dog::Id, const Map::Id>& player_game_data)const {
        auto res1 = str_hasher_(*player_game_data.second);
        auto res2 = uint64_hasher_(*player_game_data.first);
        return res1 + res2 * 97;
    }
private:
    std::hash <std::string> str_hasher_;
    std::hash<std::uint64_t> uint64_hasher_;
};

class PlayerTokens {
public:
    Token GetToken();
private:
    std::random_device random_device_;
    std::mt19937_64 generator1_{ [this] {
        std::uniform_int_distribution<std::mt19937_64::result_type> dist;
        return dist(random_device_);
    }() };
    std::mt19937_64 generator2_{ [this] {
        std::uniform_int_distribution<std::mt19937_64::result_type> dist;
        return dist(random_device_);
    }() };
};

class Players {
public:
    Players() = default;
    Players(const Players&) = delete;
    Players& operator=(const Players&) = delete;
    const Player& AddPlayer(const SessionPtr session, DogPtr dog);
    const Player* FindByDogIdAndMapId(const Dog::Id& dog_id, const Map::Id& map_id)const;
    const Player* FindByToken(const Token& token_player)const;
    Player* FindByToken(const Token& token_player);
    const Token* FindToken(const Player& player)const;

    const std::list<Player>& GetDequePlayer()const {
        return players_;
    }
    const std::unordered_map<Dog::Id, Token, DogIdHasher>& GetListTokenByDogId()const {
        return token_by_player_;
    }
   void CheckTimeActivePlayer(std::vector<InfoRemovePlayer> & list_players, std::chrono::milliseconds time_delete);
    
    void AddPlayer(Player player, Token token);

    void DeletePlayer(const Player& player);

    bool CheckDeletePlayer(const Token& token)const;


    void ClearListDeletePlayer() {
        list_delete_player_.clear();
    }

private:
    using MapTokenHasher = util::TaggedHasher<Token>;
    std::list<Player> players_;
    std::unordered_map<std::pair<const Dog::Id, const Map::Id>, Player*, HashPlayerGameData> player_by_id_dog_and_id_map_;
    std::unordered_map<Token, Player*, MapTokenHasher> player_by_token_;
    std::unordered_map <Dog::Id, Token, DogIdHasher> token_by_player_;
    std::unordered_set<Token, MapTokenHasher> list_delete_player_;
    PlayerTokens object_for_get_token_{};
};

class Game {
public:
    using MapIdHasher = util::TaggedHasher<Map::Id>;
    using Maps = std::vector<Map>;

    void AddMap(Map map);

    const Maps& GetMaps() const noexcept {
        return maps_;
    }

    const Map* FindMap(const Map::Id& id) const noexcept {
        if (auto it = map_id_to_index_.find(id); it != map_id_to_index_.end()) {
            return &maps_.at(it->second);
        }
        return nullptr;
    }

    const Player& AddPlayerInGame(const std::string &name_dog, Map::Id id_map, int count_trophei_on_the_map);

    void AddPlayer(Player player, Token token);

    const Token* GetTokenPlayer(const Player* player)const {
        return players_game_.FindToken(*player);
    }

    const Player* GetPlayerByToken(const Token& token) const {
        return players_game_.FindByToken(token);
    }

    Player* GetPlayerByToken(const Token& token) {
        return players_game_.FindByToken(token);
    }

    std::vector<InfoRemovePlayer> TickState(std::chrono::milliseconds time, loot_gen::LootGenerator& loot_gen, const tropheies::TropheiesOnTheMaps& tropheies) {
        players_game_.ClearListDeletePlayer();
        for (auto it = sessions_.begin(); it != sessions_.end(); ++it) {
            it->second->TransormGameState(time, loot_gen, tropheies);
        }
        return  CheckTimeActivePlayer();
    }

    void SetRandomStatePoint(bool res) {
        random_state_player_ = res;
    }

    SessionPtr GetGameSessiaByIdMap(Map::Id id) const;

    void AddSessionGame(SessionPtr session);

    Players& GetPlayersGame() {
        return players_game_;
    }

    const std::unordered_map<Map::Id, SessionPtr, MapIdHasher>& GetGameSessions()const {
        return sessions_;
    }

    void SetTimeRemovePlayer(std::chrono::milliseconds time) {
        time_remove_player_ = time;
    }

    bool CheckDeletePlayerGame(const Token &token)const {
        return players_game_.CheckDeletePlayer(token);
    }
   

private:
   
    using MapIdToIndex = std::unordered_map<Map::Id, size_t, MapIdHasher>;
    void AddSession(Map::Id id_map);
    std::vector<InfoRemovePlayer>CheckTimeActivePlayer();

    std::vector<Map> maps_;
    MapIdToIndex map_id_to_index_;
    std::unordered_map<Map::Id, SessionPtr, MapIdHasher> sessions_;
    Players players_game_;
    bool random_state_player_;
    std::chrono::milliseconds time_remove_player_ = DEFAULT_TIME_REMOVE_PLAYER;
};


}  // namespace model

namespace tropheies {
    using namespace std::literals;
    using TropheiId = int;
    struct Trophei {
        std::optional<std::string> name = std::nullopt;
        std::optional<std::string> file = std::nullopt;
        std::optional<std::string> type = std::nullopt;
        std::optional<int> rotation = std::nullopt;
        std::optional<std::string> color = std::nullopt;
        std::optional<double> scale = std::nullopt;
        TropheiId id = 0;
        std::int64_t weight;
    };

    class TropheiesOnTheMaps {
    public:
        using MapId = model::Map::Id;
        TropheiesOnTheMaps() = default;
        void AddTropheiOnMap(const MapId& map_id, const Trophei& trophei);
        size_t GetCountTropheiesOnTeMap(const MapId& map_id)const;
        const std::vector<Trophei>& GetListTropheiInTheMap(const MapId& map_id)const;

    private:
        using MapIdHasher = util::TaggedHasher < MapId >;
        std::unordered_map < MapId, std::vector<Trophei>, MapIdHasher> list_tropheies_by_map_id_;
    };
    
}






