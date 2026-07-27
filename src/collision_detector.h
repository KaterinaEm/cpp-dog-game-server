#pragma once
#include <algorithm>
#include <vector>
#include <stdexcept>


namespace geom {
    struct Point2D {
        double x, y;
    };
}

namespace collision_detector {

using namespace std::literals;

struct CollectionResult {
    bool IsCollected(double collect_radius) const {
        return proj_ratio >= 0 && proj_ratio <= 1 && sq_distance <= collect_radius * collect_radius;
    }

    // квадрат расстояния до точки
    double sq_distance;

    // доля пройденного отрезка
    double proj_ratio;
};

// Движемся из точки a в точку b и пытаемся подобрать точку c.
// Эта функция реализована в уроке.
CollectionResult TryCollectPoint(geom::Point2D a, geom::Point2D b, geom::Point2D c);

struct Item {
    geom::Point2D position;
    double width;
};

struct Gatherer {
    geom::Point2D start_pos;
    geom::Point2D end_pos;
    double width;
};

class ItemGathererProvider {
protected:
    ~ItemGathererProvider() = default;

public:
    virtual size_t ItemsCount() const = 0;
    virtual Item GetItem(size_t idx) const = 0;
    virtual size_t GatherersCount() const = 0;
    virtual Gatherer GetGatherer(size_t idx) const = 0;
};

class ItemGathererProviderRelease :public collision_detector::ItemGathererProvider {
public:
    virtual size_t ItemsCount() const override {
        return items_.size();
    }
    virtual collision_detector::Item GetItem(size_t idx) const override {
        if (idx >= ItemsCount()) {
            throw std::invalid_argument("Error index"s);
        }
        return items_.at(idx);
    }
    virtual size_t GatherersCount() const override {
        return gatherer_.size();
    }
    virtual collision_detector::Gatherer GetGatherer(size_t idx) const override {
        if (idx >= GatherersCount()) {
            throw std::invalid_argument("Error index"s);
        }
        return gatherer_.at(idx);
    }
    size_t AddItems(const collision_detector::Item& item) {
        items_.push_back(item);
        return items_.size() - 1;
    }

    size_t AddGatherers(const collision_detector::Gatherer& gatherer) {
        gatherer_.push_back(gatherer);
        return gatherer_.size() - 1;

    }
private:
    std::vector<collision_detector::Item> items_;
    std::vector<collision_detector::Gatherer> gatherer_;
};



struct GatheringEvent {
    size_t item_id;
    size_t gatherer_id;
    double sq_distance;
    double time;

};

std::vector<GatheringEvent> FindGatherEvents(const ItemGathererProvider& provider);

}  // namespace collision_detector