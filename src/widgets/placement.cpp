#include "placement.hpp"

#include <algorithm>
#include <cstdlib>

namespace {

constexpr int margin = 16;  // between widgets, and to the screen edge
constexpr int reach = 12;   // how close an edge must be to attract the window

int insideRange(int value, int low, int high) { return std::max(low, std::min(value, high)); }

QPoint inside(QPoint position, const QSize& window, const QRect& area) {
    return {insideRange(position.x(), area.x(), area.x() + area.width() - window.width()),
            insideRange(position.y(), area.y(), area.y() + area.height() - window.height())};
}

int nearest(int value, const QList<int>& candidates) {
    int best = value;
    int distance = reach + 1;
    for (const int candidate : candidates) {
        if (std::abs(candidate - value) < distance) {
            distance = std::abs(candidate - value);
            best = candidate;
        }
    }
    return best;
}

}  // namespace

QJsonObject toJson(const Place& place) {
    return {{"screen", place.screen},
            {"right", place.right},
            {"bottom", place.bottom},
            {"x", place.x},
            {"y", place.y}};
}

Place placeFromJson(const QJsonObject& json) {
    return {.screen = json["screen"].toString(),
            .right = json["right"].toBool(),
            .bottom = json["bottom"].toBool(),
            .x = json["x"].toInt(),
            .y = json["y"].toInt()};
}

Place placeOf(const QRect& window, const QRect& area, const QString& screen) {
    const int left = window.x() - area.x();
    const int top = window.y() - area.y();
    const int right = area.width() - left - window.width();
    const int bottom = area.height() - top - window.height();
    return {.screen = screen,
            .right = right < left,
            .bottom = bottom < top,
            .x = std::min(left, right),
            .y = std::min(top, bottom)};
}

QPoint positionFor(const Place& place, const QSize& window, const QRect& area) {
    const int x = place.right ? area.width() - window.width() - place.x : place.x;
    const int y = place.bottom ? area.height() - window.height() - place.y : place.y;
    return inside(area.topLeft() + QPoint(x, y), window, area);
}

QPoint snapped(const QRect& window, const QRect& area, const QList<QRect>& others) {
    QList<int> xs{area.x() + margin, area.x() + area.width() - window.width() - margin};
    QList<int> ys{area.y() + margin, area.y() + area.height() - window.height() - margin};
    for (const auto& other : others) {
        if (!other.adjusted(-60, -60, 60, 60).intersects(window)) continue;
        const int right = other.x() + other.width();
        const int bottom = other.y() + other.height();
        xs << other.x() << right - window.width() << right + margin
           << other.x() - window.width() - margin;
        ys << other.y() << bottom - window.height() << bottom + margin
           << other.y() - window.height() - margin;
    }
    return inside({nearest(window.x(), xs), nearest(window.y(), ys)}, window.size(), area);
}

QPoint freeSpot(const QSize& window, const QRect& area, const QList<QRect>& others) {
    const int step = 8;
    const int firstX = area.x() + area.width() - window.width() - margin;
    const int firstY = area.y() + margin;
    for (int x = firstX; x >= area.x(); x -= step) {
        for (int y = firstY; y + window.height() + margin <= area.y() + area.height(); y += step) {
            const QRect spot(QPoint(x, y), window);
            const auto taken = [&](const QRect& other) {
                return other.adjusted(-margin + 1, -margin + 1, margin - 1, margin - 1)
                    .intersects(spot);
            };
            if (std::ranges::none_of(others, taken)) return spot.topLeft();
        }
    }
    return inside({firstX, firstY}, window, area);
}
