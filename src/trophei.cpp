#include "model.h"
namespace tropheies {
    void TropheiesOnTheMaps::AddTropheiOnMap(const MapId& map_id, const Trophei & trophei) {
        auto it = list_tropheies_by_map_id_.find(map_id);
        if (it != list_tropheies_by_map_id_.end()) {
            it->second.push_back(trophei);
            return;
        }
        list_tropheies_by_map_id_[map_id].push_back(trophei);
    }

    size_t TropheiesOnTheMaps::GetCountTropheiesOnTeMap(const MapId& map_id)const {
        auto it = list_tropheies_by_map_id_.find(map_id);
        return it == list_tropheies_by_map_id_.end() ? 0 : it->second.size();
    }

    const std::vector<Trophei>& TropheiesOnTheMaps::GetListTropheiInTheMap(const MapId& map_id)const {
        static const std::vector<Trophei> empty{};
        auto it = list_tropheies_by_map_id_.find(map_id);
        return it == list_tropheies_by_map_id_.end() ? empty : it->second;
    }
};
